#include "companion/integration/network/ConnectionHooks.h"

#include "companion/component/behavior/Consumable/ClientConsumableUseSession.h"
#include "companion/component/behavior/InteractAnimation/ClientInteractSwingSession.h"
#include "companion/component/behavior/Profile/ClientProfileCache.h"
#include "companion/component/behavior/Profile/ProfileRuntime.h"
#include "companion/network/sound/ClientRangedSoundSession.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/game/IClientInstance.h>
#include <mc/client/network/LegacyClientNetworkHandler.h>
#include <mc/network/packet/DisconnectPacket.h>
#include <mc/network/packet/StartGamePacket.h>

#include <array>

namespace companion {

namespace {
void* sDisconnectTarget = nullptr;
}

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

LL_STATIC_HOOK(
    ComponentsDisconnectHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sDisconnectTarget),
    void,
    LegacyClientNetworkHandler& handler,
    NetworkIdentifier const&    source,
    DisconnectPacket const&     packet
) {
    ClientConsumableUseSession::getInstance().endConnection(handler);
    ClientInteractSwingSession::getInstance().endConnection(handler);
    ClientRangedSoundSession::getInstance().endConnection(handler);
    ClientProfileCache::getInstance().endConnection();

    origin(handler, source, packet);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for LegacyClientNetworkHandler::handle(DisconnectPacket).
constexpr std::array kHooks{SignatureHook::bind<ComponentsDisconnectHook>(
    "LegacyClientNetworkHandler::handle(DisconnectPacket)",
    "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC D8 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 50 01 00 00 FE FF FF FF 4C 89 C6 48 89 D7"_sig,
    sDisconnectTarget
)};
} // namespace

ll::Expected<> registerClientConnectionHooks() { return installSignatureHooks(kHooks); }

void unregisterClientConnectionHooks() {
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
