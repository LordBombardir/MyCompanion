#include "companion/component/behavior/InteractAnimation/ClientInteractSwingAttempt.h"

#include <ll/api/memory/Hook.h>
#include <mc/network/LoopbackPacketSender.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentsSendPacketHook,
    ll::memory::HookPriority::Normal,
    LoopbackPacketSender,
    &LoopbackPacketSender::$send,
    void,
    Packet& packet
) {
    if (ClientInteractSwingAttempt::intercept(*this, packet)) return;
    origin(packet);
}

} // namespace companion
