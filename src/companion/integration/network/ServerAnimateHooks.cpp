#include "companion/component/behavior/InteractAnimation/ServerInteractSwingBehavior.h"

#include <ll/api/memory/Hook.h>
#include <ll/api/service/Bedrock.h>
#include <mc/network/ServerNetworkHandler.h>
#include <mc/network/packet/AnimatePacket.h>

namespace companion {

// The exported override receives the NetEventCallback secondary base. Resolve
// the complete handler through the service instead of assuming its this layout.
LL_AUTO_STATIC_HOOK(
    ComponentsServerAnimateHook,
    ll::memory::HookPriority::Normal,
    ll::memory::SymbolView{"?handle@ServerNetworkHandler@@UEAAXAEBVNetworkIdentifier@@AEBVAnimatePacket@@@Z"},
    void,
    NetEventCallback*        callback,
    NetworkIdentifier const& source,
    AnimatePacket const&     packet
) {
    auto server = ll::service::getServerNetworkHandler();
    if (server && static_cast<NetEventCallback*>(&*server) == callback
        && ServerInteractSwingBehavior::vanilla(*server, source, packet)) {
        return;
    }

    origin(callback, source, packet);
}

} // namespace companion
