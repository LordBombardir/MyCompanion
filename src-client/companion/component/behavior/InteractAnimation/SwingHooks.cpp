#include "companion/component/behavior/InteractAnimation/ClientInteractSwingAttempt.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/player/LocalPlayer.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    LocalPlayerInteractSwingHook,
    ll::memory::HookPriority::Normal,
    LocalPlayer,
    &LocalPlayer::$swing,
    bool,
    ActorSwingSource source,
    HandSlot         hand
) {
    return ClientInteractSwingAttempt::run(*this, source, hand, [&] { return origin(source, hand); });
}

} // namespace companion
