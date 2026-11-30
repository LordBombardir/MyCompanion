#include "companion/component/behavior/Profile/ClientProfileCache.h"
#include "companion/component/behavior/Profile/ProfileBlockData.h"
#include "companion/component/behavior/Profile/ProfileHeadGeometry.h"
#include "companion/component/behavior/Profile/ProfileHeadPixels.h"
#include "companion/component/behavior/Profile/ProfileHeadPose.h"
#include "companion/component/behavior/Profile/ProfileHeadTransform.h"
#include "companion/component/behavior/Profile/ProfileRenderContext.h"
#include "companion/component/behavior/Profile/ProfileTexturePlayback.h"
#include "companion/profile/ProfileResolver.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/game/IClientInstance.h>
#include <mc/client/model/models/SkeletonHeadModel.h>
#include <mc/client/renderer/BaseActorRenderContext.h>
#include <mc/client/renderer/TextureGroup.h>
#include <mc/client/renderer/blockactor/BlockActorRenderData.h>
#include <mc/client/renderer/blockactor/SkullBlockRenderer.h>
#include <mc/deps/core/file/PathView.h>
#include <mc/deps/core/resource/ResourceLocation.h>
#include <mc/deps/core_graphics/ImageBuffer.h>
#include <mc/deps/minecraft_renderer/renderer/BedrockTextureData.h>
#include <mc/deps/minecraft_renderer/renderer/TexturePtr.h>
#include <mc/world/level/BlockSource.h>
#include <mc/world/level/block/actor/component/IVanillaRenderBlockActorComponent.h>

#include <array>
#include <chrono>
#include <mutex>
#include <unordered_map>

namespace companion {

namespace {

void* sPlacedSkullTarget = nullptr;
void* sGuiSkullTarget    = nullptr;
void* sRenderSkullTarget = nullptr;

std::mutex                       sTextureMutex;
std::weak_ptr<mce::TextureGroup> sTextureGroup;

struct UploadedTexture {
    ResourceLocation                         mLocation;
    mce::TexturePtr                          mTexture;
    std::weak_ptr<CachedPlayerProfile const> mOwner;
    ProfileTexturePlayback                   mPlayback{1};
    std::chrono::steady_clock::time_point    mStarted = std::chrono::steady_clock::now();
    std::array<uint32_t, 3>                  mFrames{};
};

std::unordered_map<std::string, UploadedTexture> sTextures;
constexpr size_t                                 kMaxTextures = 128;
std::recursive_mutex                             sSkullMutex;

void clearTextures() {
    if (auto group = sTextureGroup.lock()) {
        for (auto const& [key, texture] : sTextures) {
            group->unloadTexture(texture.mLocation, false);
        }
    }

    sTextures.clear();
    sTextureGroup.reset();

    clearProfileHeadGeometries();
}

// Called with sTextureMutex held, before borrowing a cached geometry model.

void synchronizeResources(std::shared_ptr<mce::TextureGroup> const& group) {
    if (sTextureGroup.lock() != group) {
        clearTextures();

        sTextureGroup = group;
    }
}

void updateAnimation(mce::TextureGroup& group, UploadedTexture& texture) {
    auto player = texture.mOwner.lock();
    if (!player || player->mAnimations.empty()) {
        return;
    }

    double const seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - texture.mStarted).count();
    auto const   frames  = texture.mPlayback.sample(player->mAnimations, seconds);
    if (frames == texture.mFrames) {
        return;
    }

    auto pixels = player->mSkin;
    for (size_t i = 0; i < player->mAnimations.size(); ++i) {
        if (!player->mAnimations[i].applyFrame(pixels, frames[i])) {
            return;
        }
    }

    mce::Image image(pixels.mWidth, pixels.mHeight, mce::ImageFormat::RGBA8Unorm, mce::ImageUsage::SRGB);
    image.setRawImage(mce::Blob(pixels.mRgba.data(), pixels.mRgba.size()));

    if (group.updateTextureInPlace(texture.mLocation, cg::ImageBuffer(std::move(image)))) {
        texture.mFrames = frames;
    }
}

std::optional<mce::TexturePtr> skinTexture(
    BaseActorRenderContext&       context,
    ResolvedProfileTexture const& skin,
    ProfileHeadLayer              layer,
    bool                          geometry
) {
    auto group = context.mClientInstance.getTextureGroup();
    if (!group) {
        return {};
    }

    auto const* pixels = skin.getImage();
    if (!pixels) {
        if (layer == ProfileHeadLayer::Outer) {
            return {};
        }

        // Fixed vanilla fallback only; the component cannot supply a resource path.
        ResourceLocation location(Core::PathView("textures/entity/alex"), ResourceFileSystem::UserPackage);
        return group->getTexture(location, false, std::nullopt, cg::TextureSetLayerType::Color);
    }

    std::scoped_lock lock(sTextureMutex);
    synchronizeResources(group);

    auto const key = skin.mKey + (geometry ? "/geometry" : (layer == ProfileHeadLayer::Outer ? "/outer" : "/base"));
    if (auto found = sTextures.find(key); found != sTextures.end()) {
        updateAnimation(*group, found->second);
        return found->second.mTexture;
    }

    if (sTextures.size() >= kMaxTextures) {
        auto entry = sTextures.begin();
        group->unloadTexture(entry->second.mLocation, false);

        sTextures.erase(entry);
    }

    auto head = geometry ? std::nullopt : makeProfileHeadPixels(pixels->mWidth, pixels->mHeight, pixels->mRgba, layer);
    if (!geometry && !head) {
        return {};
    }

    mce::Image image(
        geometry ? pixels->mWidth : head->mSize,
        geometry ? pixels->mHeight : head->mSize,
        mce::ImageFormat::RGBA8Unorm,
        mce::ImageUsage::SRGB
    );

    auto const& rgba = geometry ? pixels->mRgba : head->mRgba;
    image.setRawImage(mce::Blob(rgba.data(), rgba.size()));

    // Identifier of uploaded pixels, not a resource-pack file to load.
    auto const       path = "mycompanion/profile/" + std::to_string(std::hash<std::string>{}(key));
    ResourceLocation location(Core::PathView(path), ResourceFileSystem::UserPackage);
    auto&            uploaded = group->uploadTexture(location, cg::ImageBuffer(std::move(image)));
    mce::TexturePtr  texture(uploaded, location, cg::TextureSetLayerType::Color);

    UploadedTexture entry{std::move(location), texture, {}, ProfileTexturePlayback(std::hash<std::string>{}(key))};
    if (geometry && !skin.mIsCape) {
        entry.mOwner = skin.mPlayer;
    }

    sTextures.emplace(key, std::move(entry));
    return texture;
}

// renderInGui contains its own draw path rather than calling renderSkull.
// Change the typed color binding for this draw and restore it for vanilla heads.

class SkullTextureScope final {
    mce::TexturePtr&                     mBinding;
    mce::TexturePtr                      mPrevious;
    std::optional<ProfileHeadPose>       mPose;
    std::unique_ptr<SkeletonHeadModel>&  mModelBinding;
    std::shared_ptr<ProfileHeadGeometry> mGeometry;
    bool                                 mApplied = false;

public:
    SkullTextureScope(
        SkullBlockRenderer&           renderer,
        BaseActorRenderContext&       context,
        ResolvedProfileTexture const& skin,
        ProfileHeadLayer              layer,
        float                         scale,
        bool                          gui = false
    )
    : mBinding(renderer.mSkullTextures[3]->mTexturePtrs->mColorTexture.get()),
      mPrevious(mBinding),
      mModelBinding(renderer.mSkullGeometry.get()[3]) {
        {
            auto group = context.mClientInstance.getTextureGroup();
            if (!group) {
                return;
            }

            std::scoped_lock lock(sTextureMutex);
            synchronizeResources(group);
        }

        mGeometry           = getProfileHeadGeometry(skin, gui);
        bool const geometry = mGeometry && !mGeometry->mBorrowed && mGeometry->mModel;

        // The custom model already includes all head layers and their own UVs.
        if (geometry && layer == ProfileHeadLayer::Outer) {
            mGeometry.reset();
            return;
        }

        auto texture = skinTexture(context, skin, layer, geometry);
        if (!texture || !texture->mClientTexture.get()) {
            mGeometry.reset();
            return;
        }

        mBinding = std::move(*texture);
        mApplied = true;

        if (geometry) {
            mGeometry->mBorrowed = true;
            mModelBinding.swap(mGeometry->mModel);
        } else {
            mGeometry.reset();
        }

        if (auto const& model = renderer.mSkullGeometry.get()[3]) {
            float const factor = scale * (layer == ProfileHeadLayer::Outer ? 1.125f : 1.0f);
            mPose.emplace(model->mHead.get(), factor, mGeometry ? std::optional(mGeometry->mCenter) : std::nullopt);
        }
    }

    ~SkullTextureScope() {
        mPose.reset();
        if (mGeometry) {
            mModelBinding.swap(mGeometry->mModel);
            mGeometry->mBorrowed = false;
        }

        mBinding = std::move(mPrevious);
    }

    bool applied() const { return mApplied; }
};

} // namespace

void clearProfileTextures() {
    std::scoped_lock lock(sTextureMutex);
    clearTextures();
}

void tickProfileTextures() {
    std::scoped_lock lock(sTextureMutex);
    if (auto group = sTextureGroup.lock()) {
        synchronizeResources(group);
        for (auto& [key, texture] : sTextures) {
            updateAnimation(*group, texture);
        }
    }
}

LL_STATIC_HOOK(
    ProfilePlacedSkullRenderHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sPlacedSkullTarget),
    void,
    SkullBlockRenderer&     renderer,
    BaseActorRenderContext& context,
    BlockActorRenderData&   data
) {
    auto profile = ProfileBlockData::getProfile(&data.entity.getBlockActor());
    auto space   = ProfileRenderSpace::World;
    if (auto const* current = ProfileRenderContext::current();
        current && ProfileRenderContext::space() != ProfileRenderSpace::World) {
        profile = *current;
        space   = ProfileRenderContext::space();
    }

    ProfileRenderContext guard(std::move(profile), space);
    origin(renderer, context, data);
}

LL_STATIC_HOOK(
    ProfileGuiSkullRenderHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sGuiSkullTarget),
    void,
    SkullBlockRenderer&           renderer,
    BaseActorRenderContext&       context,
    dragon::RenderMetadata const& metadata,
    BlockActor&                   actor,
    HashedString const&           name,
    float                         x,
    float                         y,
    float                         scale,
    float                         light,
    bool                          glint
) {
    auto const* current = ProfileRenderContext::current();

    ProfileRenderContext guard(current ? std::optional<Profile>(*current) : ProfileBlockData::getProfile(&actor));
    std::unique_lock     lock(sSkullMutex);

    auto const* profile = ProfileRenderContext::current();
    if (!profile) {
        origin(renderer, context, metadata, actor, name, x, y, scale, light, glint);
        return;
    }

    auto const resolved = ClientProfileCache::getInstance().resolve(*profile);
    {
        SkullTextureScope texture(renderer, context, resolved.mSkin, ProfileHeadLayer::Base, 1.0f, true);
        origin(renderer, context, metadata, actor, name, x, y, scale, light, glint);
    }

    SkullTextureScope outer(renderer, context, resolved.mSkin, ProfileHeadLayer::Outer, 1.0f, true);
    if (outer.applied()) {
        origin(renderer, context, metadata, actor, name, x, y, scale, light, glint);
    }
}

LL_STATIC_HOOK(
    ProfileSkullTextureHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sRenderSkullTarget),
    void,
    SkullBlockRenderer&           renderer,
    BaseActorRenderContext&       context,
    dragon::RenderMetadata const& metadata,
    Vec3 const&                   position,
    int                           face,
    float                         rotation,
    HashedString const&           name,
    mce::MaterialPtr const*       material,
    mce::ClientTexture const*     forcedTexture,
    int                           breaking,
    float                         animation,
    bool                          glint
) {
    std::unique_lock lock(sSkullMutex);

    auto const* profile = ProfileRenderContext::current();
    if (!profile) {
        origin(
            renderer,
            context,
            metadata,
            position,
            face,
            rotation,
            name,
            material,
            forcedTexture,
            breaking,
            animation,
            glint
        );
        return;
    }

    auto const transform = ProfileHeadTransform::get(ProfileRenderContext::space(), position, face, rotation);
    auto const resolved  = ClientProfileCache::getInstance().resolve(*profile);
    {
        SkullTextureScope texture(renderer, context, resolved.mSkin, ProfileHeadLayer::Base, transform.mScale);
        origin(
            renderer,
            context,
            metadata,
            transform.mPosition,
            transform.mFace,
            transform.mRotation,
            name,
            material,
            forcedTexture,
            breaking,
            animation,
            glint
        );
    }

    SkullTextureScope outer(renderer, context, resolved.mSkin, ProfileHeadLayer::Outer, transform.mScale);
    if (outer.applied()) {
        origin(
            renderer,
            context,
            metadata,
            transform.mPosition,
            transform.mFace,
            transform.mRotation,
            name,
            material,
            forcedTexture,
            breaking,
            animation,
            glint
        );
    }
}

namespace {
using namespace ll::memory_literals;
// TODO: Request MCAPI for the placed, GUI and shared skull render methods.
constexpr std::array kHooks{
    SignatureHook::bind<ProfilePlacedSkullRenderHook>(
        "SkullBlockRenderer::render",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 18 01 00 00 48 8D AC 24 80 00 00 00 0F 29 BD 80 00 00 00 0F 29 75 70 48 C7 45 68 FE FF FF FF 4D 89 C6"_sig,
        sPlacedSkullTarget
    ),
    SignatureHook::bind<ProfileGuiSkullRenderHook>(
        "SkullBlockRenderer::renderInGui",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 78 01 00 00 48 8D AC 24 80 00 00 00 44 0F 29 A5 E0 00 00 00 44 0F 29 9D D0 00 00 00 44 0F 29 95 C0 00 00 00 44 0F 29 8D B0 00 00 00 44 0F 29 85 A0 00 00 00 0F 29 BD 90 00 00 00 0F 29 B5 80 00 00 00 48 C7 45 78 FE FF FF FF 4C 89 45 28"_sig,
        sGuiSkullTarget
    ),
    SignatureHook::bind<ProfileSkullTextureHook>(
        "SkullBlockRenderer::renderSkull",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC F8 00 00 00 48 8D AC 24 80 00 00 00 0F 29 75 60 48 C7 45 58 FE FF FF FF 4C 89 45 18"_sig,
        sRenderSkullTarget
    ),
};
} // namespace

ll::Expected<> registerProfileSkullRenderHooks() { return installSignatureHooks(kHooks); }

void unregisterProfileSkullRenderHooks() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
