#include "companion/component/behavior/InteractAnimation/InteractSwingOperation.h"
#include "companion/component/behavior/InteractAnimation/ServerInteractSwingAttempt.h"

#include <ll/api/memory/Hook.h>
#include <mc/server/ServerPlayer.h>
#include <mc/world/actor/Mob.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    MobInteractSwingHook,
    ll::memory::HookPriority::Normal,
    Mob,
    &Mob::$swing,
    bool,
    ActorSwingSource source,
    HandSlot         hand
) {
    return InteractSwingOperation::run(*this, source, hand, [&] { return origin(source, hand); });
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ServerPlayerInteractSwingHook,
    ll::memory::HookPriority::Normal,
    ServerPlayer,
    &ServerPlayer::$swing,
    bool,
    ActorSwingSource source,
    HandSlot         hand
) {
    return ServerInteractSwingAttempt::run(*this, source, hand, [&] { return origin(source, hand); });
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    InteractSwingDurationHook,
    ll::memory::HookPriority::Normal,
    Mob,
    &Mob::getModifiedSwingDuration,
    int,
    HandSlot hand
) {
    auto const duration = InteractSwingOperation::durationOverride(*this, hand);
    return duration ? *duration : origin(hand);
}

int readSwingDuration(Mob const& mob, HandSlot hand) { return mob.getModifiedSwingDuration(hand); }

} // namespace companion
