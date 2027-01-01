#include "companion/component/behavior/Consumable/ConsumableFoxBehavior.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/ai/goal/EatCarriedItemGoal.h>

#include <atomic>

namespace companion {

static std::atomic_bool sEnabled{false};

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoxConsumableCanUseHook,
    ll::memory::HookPriority::Normal,
    EatCarriedItemGoal,
    &EatCarriedItemGoal::$canUse,
    bool
) {
    if (sEnabled) {
        if (auto const decision = ConsumableFoxBehavior::canUse(*this)) return *decision;
    }
    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoxConsumableContinueHook,
    ll::memory::HookPriority::Normal,
    EatCarriedItemGoal,
    &EatCarriedItemGoal::$canContinueToUse,
    bool
) {
    if (sEnabled) {
        if (auto const decision = ConsumableFoxBehavior::canContinue(mMob)) return *decision;
    }
    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoxConsumableTickHook,
    ll::memory::HookPriority::Normal,
    EatCarriedItemGoal,
    &EatCarriedItemGoal::$tick,
    void
) {
    if (!sEnabled || !ConsumableFoxBehavior::tick(mMob)) origin();
}

ll::Expected<> registerConsumableFoxHooks() {
    sEnabled = true;
    return {};
}

void unregisterConsumableFoxHooks() { sEnabled = false; }

} // namespace companion
