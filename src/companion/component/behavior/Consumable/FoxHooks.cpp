#include "companion/component/behavior/Consumable/ConsumableFoxBehavior.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/ai/goal/EatCarriedItemGoal.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoxConsumableCanUseHook,
    ll::memory::HookPriority::Normal,
    EatCarriedItemGoal,
    &EatCarriedItemGoal::$canUse,
    bool
) {
    if (auto const decision = ConsumableFoxBehavior::canUse(*this)) return *decision;
    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoxConsumableContinueHook,
    ll::memory::HookPriority::Normal,
    EatCarriedItemGoal,
    &EatCarriedItemGoal::$canContinueToUse,
    bool
) {
    if (auto const decision = ConsumableFoxBehavior::canContinue(mMob)) return *decision;
    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoxConsumableTickHook,
    ll::memory::HookPriority::Normal,
    EatCarriedItemGoal,
    &EatCarriedItemGoal::$tick,
    void
) {
    if (!ConsumableFoxBehavior::tick(mMob)) origin();
}

} // namespace companion
