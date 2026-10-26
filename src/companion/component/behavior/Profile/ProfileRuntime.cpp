#include "companion/component/behavior/Profile/ProfileRuntime.h"

#include "companion/Main.h"
#include "companion/component/behavior/Profile/ProfileBlockData.h"
#include "companion/component/behavior/Profile/ProfileSync.h"
#include "companion/profile/PlayerProfileStore.h"
#include "companion/profile/ProfileGeometry.h"
#include "companion/profile/ProfileHeadAppearance.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <utility>

#include <ll/api/event/EventBus.h>
#include <ll/api/event/player/PlayerDisconnectEvent.h>
#include <ll/api/event/player/PlayerJoinEvent.h>
#include <mc/deps/json/Reader.h>
#include <mc/platform/UUID.h>
#include <mc/world/actor/player/AnimatedImageData.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/actor/player/SerializedSkinImpl.h>
#include <mc/world/actor/player/SerializedSkinRef.h>

namespace companion {

namespace {

std::atomic_bool       sEnabled{false};
ll::event::ListenerPtr sJoinListener;
ll::event::ListenerPtr sDisconnectListener;

ProfileImage captureImage(mce::Image const& image, uint32_t frameHeight = 0) {
    uint32_t const height = frameHeight ? frameHeight : image.mHeight;
    if (image.mWidth == 0 || height == 0 || image.mWidth > 1024 || height > 1024 || height > image.mHeight
        || image.mHeight > 16384) {
        return {};
    }

    size_t const count      = static_cast<size_t>(image.mWidth) * image.mHeight;
    size_t const frameCount = static_cast<size_t>(image.mWidth) * height;

    ProfileImage result{image.mWidth, height, {}};
    if (image.imageFormat == mce::ImageFormat::RGBA8Unorm && image.mImageBytes.size() == count * 4) {
        result.mRgba.assign(image.mImageBytes.data(), image.mImageBytes.data() + frameCount * 4);
    } else if (image.imageFormat == mce::ImageFormat::RGB8Unorm && image.mImageBytes.size() == count * 3) {
        result.mRgba.reserve(frameCount * 4);
        for (size_t i = 0; i < frameCount; ++i) {
            auto const* rgb = image.mImageBytes.data() + i * 3;
            result.mRgba.insert(result.mRgba.end(), {rgb[0], rgb[1], rgb[2], 255});
        }
    }

    return result;
}

std::optional<std::string> extractGeometry(SerializedSkinImpl const& data, std::string_view name, bool completeBase) {
    auto geometry = ProfileGeometry::extract(data.mGeometryDataMutable.get(), name, completeBase);
    return geometry ? std::move(geometry) : ProfileGeometry::extract(data.mGeometryData.get(), name, completeBase);
}

std::optional<ProfileHeadAppearance> capturePersonaHead(SerializedSkinImpl const& data) {
    auto const& patch = data.mResourcePatch.get();
    Json::Value resourcePatch;
    if (patch.size() > 65536 || !Json::Reader().parse(patch, resourcePatch, false)) {
        return std::nullopt;
    }

    auto const& bindings = std::as_const(resourcePatch)["geometry"];
    if (!bindings.isObject()) {
        return std::nullopt;
    }

    auto const& images = data.mSkinAnimatedImages.get();
    if (images.size() > 3) {
        return std::nullopt;
    }

    for (auto const& [key, type] : {
             std::pair{"animated_face",    persona::AnimatedTextureType::Face       },
             std::pair{"animated_32x32",   persona::AnimatedTextureType::Body32x32  },
             std::pair{"animated_128x128", persona::AnimatedTextureType::Body128x128}
    }) {
        if (bindings.isMember(key)
            && (!bindings[key].isString() || std::none_of(images.begin(), images.end(), [&](auto const& image) {
                   return image.mType == type;
               }))) {
            return std::nullopt;
        }
    }

    std::vector<ProfileHeadLayerData> layers;

    auto geometry = extractGeometry(data, data.mDefaultGeometryName.get(), false);
    if (!geometry) {
        return std::nullopt;
    }

    layers.push_back({std::move(*geometry), captureImage(data.mSkinImage.get()), data.mSkinImage->mHeight});
    for (auto const& animation : images) {
        char const* key = nullptr;

        switch (animation.mType) {
        case persona::AnimatedTextureType::Face:
            key = "animated_face";
            break;
        case persona::AnimatedTextureType::Body32x32:
            key = "animated_32x32";
            break;
        case persona::AnimatedTextureType::Body128x128:
            key = "animated_128x128";
            break;
        default:
            continue;
        }

        auto const& binding = std::as_const(resourcePatch)["geometry"][key];
        if (!binding.isString()) {
            continue;
        }

        auto geometry = extractGeometry(data, binding.asString(""), false);
        if (!geometry) {
            return std::nullopt;
        }

        float const frames = animation.mFrames;
        auto const& image  = animation.mImage.get();
        if (!std::isfinite(frames) || frames < 1 || frames > 16384 || std::floor(frames) != frames
            || image.mHeight % static_cast<uint32_t>(frames) != 0) {
            return std::nullopt;
        }

        auto                 pixels = captureImage(image, image.mHeight / static_cast<uint32_t>(frames));
        ProfileHeadLayerData layer{std::move(*geometry), std::move(pixels), image.mHeight};
        size_t const         count = static_cast<size_t>(image.mWidth) * image.mHeight;

        if (frames > 1 && frames <= ProfileTextureAnimation::kMaxFrames
            && count <= ProfileTextureAnimation::kMaxBytes / 4 && layer.mImage.isValid()) {
            ProfileTextureAnimation texture;
            texture.mWidth      = layer.mImage.mWidth;
            texture.mHeight     = layer.mImage.mHeight;
            texture.mFrames     = static_cast<uint32_t>(frames);
            texture.mExpression = animation.mType == persona::AnimatedTextureType::Face
                                       && animation.mAnimationExpression == persona::AnimationExpression::Blinking
                                    ? ProfileAnimationExpression::Blinking
                                    : ProfileAnimationExpression::Linear;
            if (image.imageFormat == mce::ImageFormat::RGBA8Unorm) {
                texture.mRgba.assign(image.mImageBytes.data(), image.mImageBytes.data() + count * 4);
            } else {
                texture.mRgba.reserve(count * 4);
                for (size_t i = 0; i < count; ++i) {
                    auto const* rgb = image.mImageBytes.data() + i * 3;
                    texture.mRgba.insert(texture.mRgba.end(), {rgb[0], rgb[1], rgb[2], 255});
                }
            }

            layer.mAnimation = std::move(texture);
        }

        layers.push_back(std::move(layer));
    }

    return ProfileHeadAppearance::assemble(layers);
}

std::optional<CachedPlayerProfile>
captureProfile(std::string id, std::string_view name, SerializedSkinImpl const& data) {
    CachedPlayerProfile profile;
    profile.mId          = std::move(id);
    profile.mName        = name;
    profile.mModel       = data.mArmSizeType == SharedTypes::persona::ArmSizeType::Wide ? "wide" : "slim";
    profile.mCape        = captureImage(data.mCapeImage.get());
    profile.mSkinAliases = {data.mId.get(), data.mFullId.get(), data.mProfileHash.get()};

    if (data.mIsPersona) {
        auto appearance = capturePersonaHead(data);
        if (!appearance) {
            // Join may expose a Persona before its geometry/layers are available.
            // Its raw atlas is not a classic skin: keep the last complete record
            // until a subsequent server-side skin update supplies the full head.
            return std::nullopt;
        }

        profile.mSkin       = std::move(appearance->mImage);
        profile.mGeometry   = std::move(appearance->mGeometry);
        profile.mAnimations = std::move(appearance->mAnimations);
    } else {
        profile.mSkin = captureImage(data.mSkinImage.get());
        if (auto geometry = extractGeometry(data, data.mDefaultGeometryName.get(), true)) {
            profile.mGeometry = std::move(*geometry);
        }
    }

    if (!profile.mSkin.isValid()) {
        return std::nullopt;
    }

    if (profile.mCape.isValid()) {
        profile.mCapeAliases = {data.mCapeId.get()};
    }

    return profile;
}

} // namespace

ll::Expected<> enableProfileRuntime() {
    if (sEnabled) {
        return {};
    }
    try {
        sJoinListener = ll::event::EventBus::getInstance().emplaceListener<ll::event::PlayerJoinEvent>([](auto& event) {
            cachePlayerProfile(event.self());
        });
        sDisconnectListener =
            ll::event::EventBus::getInstance().emplaceListener<ll::event::PlayerDisconnectEvent>([](auto& event) {
                removeProfileSubscriber(event.self());
            });
    } catch (std::exception const& exception) {
        disableProfileRuntime();
        return ll::makeStringError("Could not register local profile cache listener: " + std::string(exception.what()));
    }

    if (!sJoinListener || !sDisconnectListener) {
        disableProfileRuntime();
        return ll::makeStringError("Could not register local profile cache listener");
    }

    sEnabled = true;
    return {};
}

void disableProfileRuntime() {
    sEnabled = false;
    if (sDisconnectListener) {
        ll::event::EventBus::getInstance().removeListener(sDisconnectListener);
    }

    sDisconnectListener.reset();
    if (sJoinListener) {
        ll::event::EventBus::getInstance().removeListener(sJoinListener);
    }

    sJoinListener.reset();
    clearProfileSubscribers();

    ProfileBlockData::clear();
    PlayerProfileStore::getInstance().close();
}

bool isProfileRuntimeEnabled() { return sEnabled; }

static void cacheServerProfile(mce::UUID const& id, std::string_view name, SerializedSkinRef const& skin) {
    if (!sEnabled) {
        return;
    }

    auto const& owner = skin.mSkinImpl.get();
    if (!owner) {
        return;
    }

    auto profile = captureProfile(id.asString(), name, owner->mObject);
    if (!profile) {
        return;
    }

    auto& store = PlayerProfileStore::getInstance();

    auto const revision = store.getRevision();
    if (auto result = store.put(*profile); !result) {
        Main::getInstance().getSelf().getLogger().warn("Local player profile cache: {}", result.error().message());
    } else if (store.getRevision() != revision) {
        notifyProfileRevisionChanged();
    }
}

void cachePlayerProfile(Player const& player) {
    if (!sEnabled || player.isClientSide()) {
        return;
    }

    if (auto result = ensureServerProfileStore(); !result) {
        Main::getInstance().getSelf().getLogger().warn("Server profile cache: {}", result.error().message());
        return;
    }

    auto const& skin = player.mSkin.get();
    if (skin) {
        cacheServerProfile(player.getUuid(), player.getRealName(), *skin);
    }
}

} // namespace companion
