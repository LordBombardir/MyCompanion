#include "companion/Main.h"
#include "companion/component/behavior/Profile/ProfileRuntime.h"
#include "companion/component/behavior/Profile/ProfileSync.h"
#include "companion/component/types/ProfileComponent.h"
#include "companion/profile/PlayerProfileStore.h"
#include "companion/profile/ProfilePackets.h"
#include "companion/profile/ProfileResolver.h"

#include <algorithm>
#include <chrono>

#include <ll/api/memory/Hook.h>
#include <ll/api/service/Bedrock.h>
#include <mc/network/NetworkIdentifierWithSubId.h>
#include <mc/network/ServerNetworkHandler.h>
#include <mc/server/ServerPlayer.h>
#include <mc/world/level/Level.h>

#include <mutex>
#include <vector>

namespace companion {

struct ProfileSubscriber {
    NetworkIdentifierWithSubId            mConnection;
    std::chrono::steady_clock::time_point mWindow;
    size_t                                mRequests = 0;
};

static std::mutex                     sMutex;
static std::vector<ProfileSubscriber> sSubscribers;
static Level const*                   sOwnerLevel = nullptr;

static bool allowRequest(NetworkIdentifier const& id, SubClientId subId) {
    std::scoped_lock lock(sMutex);
    auto             found = std::find_if(sSubscribers.begin(), sSubscribers.end(), [&](auto const& entry) {
        return entry.mConnection.id == id && entry.mConnection.subClientId == subId;
    });
    auto const       now   = std::chrono::steady_clock::now();
    if (found == sSubscribers.end()) {
        sSubscribers.push_back({
            {id, subId},
            now,
            1
        });
        return true;
    }

    if (now - found->mWindow >= std::chrono::seconds(1)) {
        found->mWindow   = now;
        found->mRequests = 0;
    }

    return ++found->mRequests <= 16;
}

class ServerProfileRequestHandler final
: public ll::network::PacketHandlerBase<ServerProfileRequestHandler, ProfileRequestPacket> {
public:
    void handlePacket(
        NetworkIdentifier const& source,
        NetEventCallback&        callback,
        ll::network::PacketSide,
        ProfileRequestPacket const& request
    ) const {
        auto server = ll::service::getServerNetworkHandler();
        if (!isProfileRuntimeEnabled() || !server || static_cast<NetEventCallback*>(&*server) != &callback) {
            return;
        }
        auto* player = server->_getServerPlayer(source, request.mSenderSubId);
        if (!player || player->isClientSide() || !ProfileResponsePacket::canSendTo(*player)
            || !allowRequest(source, request.mSenderSubId)) {
            return;
        }

        if (!ensureServerProfileStore()) {
            return;
        }

        auto tag = CompoundTag::fromBinaryNbt(request.mProfile);
        if (!tag) {
            return;
        }

        auto normalized = ProfileComponent().normalize(CompoundTagVariant(std::move(*tag)));
        if (!normalized) {
            return;
        }

        auto profile = ProfileComponent::decode(*normalized);
        if (!profile) {
            return;
        }
        auto&       store    = PlayerProfileStore::getInstance();
        auto const  revision = store.getRevision();
        auto        resolved = ProfileResolver::resolve(*profile);
        CompoundTag response;
        response["model"] = resolved.mModel;
        if (auto const* skin = resolved.mSkin.getImage()) {
            response["skin"] = skin->toNbt();
            ProfileTextureAnimation::writeAll(response, resolved.mSkin.mPlayer->mAnimations);
            if (!resolved.mSkin.mPlayer->mGeometry.empty()) {
                response["geometry"] = resolved.mSkin.mPlayer->mGeometry;
            }
        }

        if (auto const* cape = resolved.mCape.getImage()) {
            response["cape"] = cape->toNbt();
        }

        auto data = response.toBinaryNbt();
        if (data.size() > ProfileResponsePacket::MaxBytes && response.erase("skin_animations")) {
            // Preserve a usable static head if animation strips exceed the
            // transfer budget together with a large skin or cape.
            data = response.toBinaryNbt();
        }
        if (data.size() > ProfileResponsePacket::MaxBytes) {
            return;
        }

        for (size_t offset = 0; offset < data.size(); offset += ProfileResponsePacket::ChunkBytes) {
            if (!ProfileResponsePacket::canSendTo(*player)) break;
            ProfileResponsePacket packet;
            packet.mRequestId  = request.mRequestId;
            packet.mRevision   = revision;
            packet.mTotalBytes = static_cast<uint32_t>(data.size());
            packet.mOffset     = static_cast<uint32_t>(offset);
            packet.mData       = data.substr(offset, ProfileResponsePacket::ChunkBytes);
            packet.sendTo(*player);
        }
    }
};

ll::Expected<> ensureServerProfileStore() {
    auto level = ll::service::getLevel();
    if (!level || level->isClientSide()) {
        return ll::makeStringError("Profile storage is available only to the server");
    }

    auto result = PlayerProfileStore::getInstance().open(Main::getInstance().getSelf().getDataDir());
    if (result) {
        std::scoped_lock lock(sMutex);
        sOwnerLevel = &*level;
    }

    return result;
}

void notifyProfileRevisionChanged() {
    std::vector<NetworkIdentifierWithSubId> recipients;
    {
        std::scoped_lock lock(sMutex);
        for (auto const& subscriber : sSubscribers) {
            recipients.push_back(subscriber.mConnection);
        }
    }

    ProfileResponsePacket packet;
    packet.mRevision = PlayerProfileStore::getInstance().getRevision();
    for (auto const& connection : recipients) {
        if (ProfileResponsePacket::canSendTo(connection.id)) packet.sendToClient(connection);
    }
}

void removeProfileSubscriber(Player const& player) {
    std::scoped_lock lock(sMutex);
    std::erase_if(sSubscribers, [&](auto const& entry) {
        return entry.mConnection.id == player.getNetworkIdentifier()
            && entry.mConnection.subClientId == player.getClientSubId();
    });
}

void clearProfileSubscribers() {
    std::scoped_lock lock(sMutex);
    sSubscribers.clear();
    sOwnerLevel = nullptr;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ServerProfileLevelDestructorHook,
    ll::memory::HookPriority::Normal,
    Level,
    &Level::$dtor,
    void
) {
    bool owned = false;
    {
        std::scoped_lock lock(sMutex);
        owned = sOwnerLevel == this;
        if (owned) {
            sOwnerLevel = nullptr;
            sSubscribers.clear();
        }
    }

    if (owned) {
        PlayerProfileStore::getInstance().close();
    }

    origin();
}

} // namespace companion
