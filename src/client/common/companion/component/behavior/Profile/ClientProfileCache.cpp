#include "companion/component/behavior/Profile/ClientProfileCache.h"

#include "companion/component/behavior/Profile/ProfileRenderContext.h"
#include "companion/component/types/ProfileComponent.h"
#include "companion/component/util/NbtUtils.h"
#include "companion/profile/ProfileGeometry.h"
#include "companion/profile/ProfilePackets.h"

#include <algorithm>

#include <ll/api/event/EventBus.h>
#include <ll/api/event/client/ClientCancelJoinLevelEvent.h>
#include <ll/api/event/client/ClientExitLevelEvent.h>
#include <ll/api/event/client/ClientStartJoinLevelEvent.h>
#include <ll/api/event/render/UIRenderEvent.h>
#include <ll/api/event/world/ClientLevelTickEvent.h>

#include <vector>

namespace companion {

static constexpr size_t                    MaxEntries    = 128;
static constexpr size_t                    MaxCacheBytes = 32 * 1024 * 1024;
static constexpr size_t                    MaxPending    = 8;
static constexpr size_t                    MaxInFlight   = 2;
static std::vector<ll::event::ListenerPtr> sListeners;

static bool sameTexture(ResolvedProfileTexture const& first, ResolvedProfileTexture const& second) {
    auto const* a = first.getImage();
    auto const* b = second.getImage();

    if (!a || !b) {
        return !a && !b;
    }
    if (*a != *b) {
        return false;
    }

    return first.mIsCape
        || (first.mPlayer->mGeometry == second.mPlayer->mGeometry
            && first.mPlayer->mAnimations == second.mPlayer->mAnimations);
}

static bool sameAppearance(ResolvedProfile const& first, ResolvedProfile const& second) {
    return first.mModel == second.mModel && sameTexture(first.mSkin, second.mSkin)
        && sameTexture(first.mCape, second.mCape);
}

static std::optional<ResolvedProfile> decodeResponse(CompoundTag const& tag, std::string const& key) {
    auto player = std::make_shared<CachedPlayerProfile>();

    ResolvedProfile result;

    auto const* model = nbt::find(tag, "model");
    if (!model || !model->is_string()) {
        return std::nullopt;
    }

    result.mModel = model->get<StringTag>();
    if (result.mModel != "slim" && result.mModel != "wide") {
        return std::nullopt;
    }

    if (auto const* skin = nbt::find(tag, "skin")) {
        if (!skin->is_object()) {
            return std::nullopt;
        }

        auto image = ProfileImage::fromNbt(skin->get<CompoundTag>());
        if (!image) {
            return std::nullopt;
        }

        player->mSkin = std::move(*image);
        result.mSkin  = {key, player, false};
    }

    if (auto const* cape = nbt::find(tag, "cape")) {
        if (!cape->is_object()) {
            return std::nullopt;
        }

        auto image = ProfileImage::fromNbt(cape->get<CompoundTag>());
        if (!image) {
            return std::nullopt;
        }

        player->mCape = std::move(*image);
        result.mCape  = {"cape/" + key, player, true};
    }

    if (auto const* geometry = nbt::find(tag, "geometry")) {
        if (!geometry->is_string() || !ProfileGeometry::read(geometry->get<StringTag>())) {
            return std::nullopt;
        }

        player->mGeometry = geometry->get<StringTag>();
    }

    auto animations = ProfileTextureAnimation::readAll(tag, player->mSkin);
    if (!animations) {
        return std::nullopt;
    }

    player->mAnimations = std::move(*animations);
    return result;
}

ClientProfileCache& ClientProfileCache::getInstance() {
    static ClientProfileCache cache;
    return cache;
}

ResolvedProfile ClientProfileCache::resolve(Profile const& profile) {
    auto       key       = ProfileComponent::encode(profile).toBinaryNbt();
    bool const supported = ProfileRequestPacket::canSendToServer();

    std::scoped_lock lock(mMutex);
    if (!mServer) {
        return {};
    }

    auto found = mEntries.find(key);
    if (found != mEntries.end()
        && (found->second.mServerRevision >= mServerRevision
            || (!found->second.mDynamic && found->second.mProfile.mSkin.getImage()))) {
        return found->second.mProfile;
    }

    bool const pending =
        std::any_of(mPending.begin(), mPending.end(), [&](auto const& entry) { return entry.second.mKey == key; });
    if (supported && !pending && mPending.size() < MaxPending && key.size() <= ProfileRequestPacket::MaxProfileBytes) {
        mPending.emplace(++mNextRequest, Pending{key, std::chrono::steady_clock::now(), profile.isDynamic()});
    }

    // Keep displaying the last complete appearance while its replacement is in flight.
    return found != mEntries.end() ? found->second.mProfile : ResolvedProfile{};
}

void ClientProfileCache::beginConnection(NetworkIdentifier const& source, NetEventCallback& callback) {
    endConnection();
    std::scoped_lock lock(mMutex);
    mServer   = source;
    mCallback = &callback;
}

void ClientProfileCache::endConnection() {
    {
        std::scoped_lock lock(mMutex);
        mServer.reset();
        mCallback       = nullptr;
        mServerRevision = 0;
        mPending.clear();
        mEntries.clear();
        mCacheBytes = 0;
        ++mRevision;
    }
    clearProfileTextures();
}

void ClientProfileCache::tick() {
    ProfileRequestPacket packet;
    bool const           supported = ProfileRequestPacket::canSendToServer();
    {
        std::scoped_lock lock(mMutex);
        if (!mServer) {
            return;
        }

        auto const now = std::chrono::steady_clock::now();
        phmap::erase_if(mPending, [&](auto const& entry) {
            return now - entry.second.mCreated >= std::chrono::seconds(5);
        });

        if (!supported || now - mLastRequest < std::chrono::milliseconds(100)) {
            return;
        }

        size_t const inFlight =
            std::count_if(mPending.begin(), mPending.end(), [](auto const& entry) { return entry.second.mSent; });
        if (inFlight >= MaxInFlight) {
            return;
        }

        auto next =
            std::find_if(mPending.begin(), mPending.end(), [](auto const& entry) { return !entry.second.mSent; });
        if (next == mPending.end()) {
            return;
        }

        next->second.mSent = true;
        packet.mRequestId  = next->first;
        packet.mProfile    = next->second.mKey;

        mLastRequest = now;
    }
    packet.sendToServer();
}

void ClientProfileCache::receive(
    NetworkIdentifier const&     source,
    NetEventCallback&            callback,
    ProfileResponsePacket const& response
) {
    std::scoped_lock lock(mMutex);
    if (!mServer || *mServer != source || mCallback != &callback || response.mRevision < mServerRevision) {
        return;
    }

    if (response.mRequestId == 0) {
        if (response.mRevision > mServerRevision) {
            mServerRevision = response.mRevision;
            mPending.clear();
        }
        return;
    }

    auto found = mPending.find(response.mRequestId);
    if (found == mPending.end() || !found->second.mSent) {
        return;
    }

    auto& pending = found->second;
    if (pending.mServerRevision != 0 && pending.mServerRevision != response.mRevision) {
        mPending.erase(found);
        return;
    }

    pending.mServerRevision = response.mRevision;
    if (!pending.mTransfer.append(response.mTotalBytes, response.mOffset, response.mData)) {
        mPending.erase(found);
        return;
    }

    if (!pending.mTransfer.isComplete()) {
        return;
    }

    auto tag = CompoundTag::fromBinaryNbt(pending.mTransfer.data());

    auto const imageKey = "server-profile/" + std::to_string(response.mRequestId);

    auto resolved = tag ? decodeResponse(*tag, imageKey) : std::nullopt;
    if (resolved) {
        if (response.mRevision > mServerRevision) {
            mServerRevision = response.mRevision;
            phmap::erase_if(mPending, [&](auto const& entry) { return entry.first != response.mRequestId; });
        }

        if (auto previous = mEntries.find(pending.mKey); previous != mEntries.end()) {
            if (sameAppearance(previous->second.mProfile, *resolved)) {
                // Reuse the original record/key: its GPU resources and animation
                // timeline remain valid when another player's profile changes.
                previous->second.mServerRevision = response.mRevision;
                previous->second.mDynamic        = pending.mDynamic;
                mPending.erase(response.mRequestId);
                return;
            }
            mCacheBytes -= previous->second.mBytes;
            mEntries.erase(previous);
        }
        size_t const bytes = pending.mTransfer.data().size() + pending.mKey.size();
        while (!mEntries.empty() && (mEntries.size() >= MaxEntries || mCacheBytes + bytes > MaxCacheBytes)) {
            auto entry   = mEntries.begin();
            mCacheBytes -= entry->second.mBytes;

            mEntries.erase(entry);
        }

        mEntries.emplace(pending.mKey, Entry{std::move(*resolved), bytes, response.mRevision, pending.mDynamic});

        mCacheBytes += bytes;
        ++mRevision;
    }

    mPending.erase(response.mRequestId);
}

ll::Expected<> enableClientProfiles() {
    if (!sListeners.empty()) {
        return {};
    }

    try {
        auto& bus = ll::event::EventBus::getInstance();
        sListeners.push_back(bus.emplaceListener<ll::event::ClientStartJoinLevelEvent>([](auto&) {
            ClientProfileCache::getInstance().endConnection();
        }));
        sListeners.push_back(bus.emplaceListener<ll::event::ClientExitLevelEvent>([](auto&) {
            ClientProfileCache::getInstance().endConnection();
        }));
        sListeners.push_back(bus.emplaceListener<ll::event::ClientCancelJoinLevelEvent>([](auto&) {
            ClientProfileCache::getInstance().endConnection();
        }));
        sListeners.push_back(bus.emplaceListener<ll::event::ClientLevelTickEvent>([](auto&) {
            ClientProfileCache::getInstance().tick();
        }));
        sListeners.push_back(bus.emplaceListener<ll::event::BeforeUIRenderEvent>([](auto&) { tickProfileTextures(); }));
    } catch (std::exception const& error) {
        disableClientProfiles();
        return ll::makeStringError(error.what());
    }

    if (std::any_of(sListeners.begin(), sListeners.end(), [](auto const& listener) { return !listener; })) {
        disableClientProfiles();
        return ll::makeStringError("Could not register profile session listeners");
    }

    return {};
}

void disableClientProfiles() {
    for (auto it = sListeners.rbegin(); it != sListeners.rend(); ++it) {
        if (*it) {
            ll::event::EventBus::getInstance().removeListener(*it);
        }
    }

    sListeners.clear();
    ClientProfileCache::getInstance().endConnection();
}

} // namespace companion
