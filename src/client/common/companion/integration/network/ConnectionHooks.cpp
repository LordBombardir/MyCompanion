
#include "companion/component/behavior/Consumable/ClientConsumableUseSession.h"
#include "companion/component/behavior/InteractAnimation/ClientInteractSwingSession.h"
#include "companion/component/behavior/Profile/ClientProfileCache.h"
#include "companion/component/behavior/Profile/ProfileRuntime.h"
#include "companion/network/sound/ClientRangedSoundSession.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/game/IClientInstance.h>
#include <mc/client/network/LegacyClientNetworkHandler.h>
#include <mc/network/packet/DisconnectPacket.h>
#include <mc/network/packet/StartGamePacket.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentsStartGameHook,
    ll::memory::HookPriority::Normal,
    LegacyClientNetworkHandler,
    static_cast<void (LegacyClientNetworkHandler::*)(NetworkIdentifier const&, StartGamePacket const&)>(
        &LegacyClientNetworkHandler::$handle
    ),
    void,
    NetworkIdentifier const& source,
    StartGamePacket const&   packet
) {
    auto& swing       = ClientInteractSwingSession::getInstance();
    auto& consumption = ClientConsumableUseSession::getInstance();

    consumption.endConnection(*this);
    swing.endConnection(*this);
    ClientRangedSoundSession::getInstance().endConnection(*this);

    if (isProfileRuntimeEnabled()) {
        ClientProfileCache::getInstance().beginConnection(source, *this);
    }

    origin(source, packet);

    IClientInstance& client = mClient;

    consumption.beginConnection(source, *this, client);
    swing.beginConnection(source, *this, client);

    ClientRangedSoundSession::getInstance().beginConnection(source, *this, client);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentsDisconnectHook,
    ll::memory::HookPriority::Normal,
    LegacyClientNetworkHandler,
    static_cast<void (LegacyClientNetworkHandler::*)(NetworkIdentifier const&, DisconnectPacket const&)>(
        &LegacyClientNetworkHandler::$handle
    ),
    void,
    NetworkIdentifier const& source,
    DisconnectPacket const&  packet
) {
    ClientConsumableUseSession::getInstance().endConnection(*this);
    ClientInteractSwingSession::getInstance().endConnection(*this);
    ClientRangedSoundSession::getInstance().endConnection(*this);
    ClientProfileCache::getInstance().endConnection();

    origin(source, packet);
}

} // namespace companion
