#include "companion/component/behavior/Consumable/ConsumableAnimationState.h"
#include "companion/component/behavior/Consumable/ConsumablePoseContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/player/Player.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerConsumableRemainingHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::$getItemUseDuration,
    int
) {
    auto const remaining = ConsumablePoseContext::remainingOverride(*this);
    return remaining ? *remaining : origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerConsumableBlockingHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::$isBlocking,
    bool
) {
    auto const blocking = ConsumablePoseContext::blockingOverride(*this);
    return blocking ? *blocking : origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerConsumableStartupProgressHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::$getItemUseStartupProgress,
    float
) {
    auto const state = ConsumableAnimationState::get(*this);
    return state ? state->startupProgress() : origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerConsumableIntervalProgressHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::$getItemUseIntervalProgress,
    float
) {
    auto const state = ConsumableAnimationState::get(*this);
    return state ? state->intervalProgress() : origin();
}

} // namespace companion
