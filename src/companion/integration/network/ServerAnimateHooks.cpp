#include "companion/component/behavior/InteractAnimation/ServerInteractSwingBehavior.h"

#include <ll/api/memory/Hook.h>
#include <ll/api/service/Bedrock.h>
#include <mc/network/ServerNetworkHandler.h>
#include <mc/network/packet/AnimatePacket.h>

namespace companion {

// The exported override receives the NetEventCallback secondary base.
// Recover the complete handler with thisFor before accessing it.
LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentsServerAnimateHook,
    ll::memory::HookPriority::Normal,
    ServerNetworkHandler,
    static_cast<void (ServerNetworkHandler::*)(NetworkIdentifier const&, AnimatePacket const&)>(
        &ServerNetworkHandler::$handle
    ),
    void,
    NetworkIdentifier const& source,
    AnimatePacket const&     packet
) {
    auto server = ll::service::getServerNetworkHandler();
    if (server && &*server == thisFor<NetEventCallback>()
        && ServerInteractSwingBehavior::vanilla(*server, source, packet)) {
        return;
    }

    origin(source, packet);
}

} // namespace companion
