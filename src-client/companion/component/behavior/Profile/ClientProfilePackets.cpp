#include "companion/component/behavior/Profile/ClientProfileCache.h"
#include "companion/component/behavior/Profile/ProfileRuntime.h"
#include "companion/profile/ProfilePackets.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/network/LegacyClientNetworkHandler.h>
#include <mc/network/packet/DisconnectPacket.h>
#include <mc/network/packet/StartGamePacket.h>

namespace companion {

namespace {

class ClientProfileResponseHandler final
: public ll::network::PacketHandlerBase<ClientProfileResponseHandler, ProfileResponsePacket> {
public:
    void handlePacket(
        NetworkIdentifier const&     source,
        NetEventCallback&            callback,
        ProfileResponsePacket const& packet
    ) const {
        ClientProfileCache::getInstance().receive(source, callback, packet);
    }
};

} // namespace

LL_AUTO_TYPE_INSTANCE_HOOK(
    ProfileStartGameHook,
    ll::memory::HookPriority::Normal,
    LegacyClientNetworkHandler,
    static_cast<void (LegacyClientNetworkHandler::*)(NetworkIdentifier const&, StartGamePacket const&)>(
        &LegacyClientNetworkHandler::$handle
    ),
    void,
    NetworkIdentifier const& source,
    StartGamePacket const&   packet
) {
    if (isProfileRuntimeEnabled()) {
        ClientProfileCache::getInstance().beginConnection(source, *this);
    }

    origin(source, packet);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ProfileDisconnectHook,
    ll::memory::HookPriority::Normal,
    LegacyClientNetworkHandler,
    static_cast<void (LegacyClientNetworkHandler::*)(NetworkIdentifier const&, DisconnectPacket const&)>(
        &LegacyClientNetworkHandler::$handle
    ),
    void,
    NetworkIdentifier const& source,
    DisconnectPacket const&  packet
) {
    ClientProfileCache::getInstance().endConnection();
    origin(source, packet);
}

} // namespace companion
