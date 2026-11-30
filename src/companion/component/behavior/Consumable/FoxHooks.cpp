#include "companion/component/behavior/Consumable/ConsumableFoxBehavior.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/ai/goal/EatCarriedItemGoal.h>

#include <array>
#include <atomic>

namespace companion {

namespace {
void*            sCanUseTarget      = nullptr;
void*            sCanContinueTarget = nullptr;
void*            sTickTarget        = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

LL_STATIC_HOOK(
    FoxConsumableCanUseHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sCanUseTarget),
    bool,
    EatCarriedItemGoal& goal
) {
    if (sEnabled) {
        if (auto const decision = ConsumableFoxBehavior::canUse(goal)) return *decision;
    }
    return origin(goal);
}

LL_STATIC_HOOK(
    FoxConsumableContinueHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sCanContinueTarget),
    bool,
    EatCarriedItemGoal& goal
) {
    if (sEnabled) {
        if (auto const decision = ConsumableFoxBehavior::canContinue(goal.mMob)) return *decision;
    }
    return origin(goal);
}

LL_STATIC_HOOK(
    FoxConsumableTickHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sTickTarget),
    void,
    EatCarriedItemGoal& goal
) {
    if (!sEnabled || !ConsumableFoxBehavior::tick(goal.mMob)) origin(goal);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for EatCarriedItemGoal::canUse, canContinueToUse and tick.
constexpr std::array kHooks{
    SignatureHook::bind<FoxConsumableCanUseHook>(
        "EatCarriedItemGoal::canUse",
        "56 57 48 83 EC 28 48 89 CE 48 8B 49 30 48 8B 01 48 8B 80 68 02 00 00 FF 15 ?? ?? ?? ?? 48 89 C7 0F B6 40 22 3A 05 ?? ?? ?? ??"_sig,
        sCanUseTarget
    ),
    SignatureHook::bind<FoxConsumableContinueHook>(
        "EatCarriedItemGoal::canContinueToUse",
        "56 48 83 EC 20 48 8B 49 30 48 8B 01 48 8B 80 68 02 00 00 FF 15 ?? ?? ?? ?? 48 89 C6 0F B6 40 22 3A 05 ?? ?? ?? ?? 75 ??"_sig,
        sCanContinueTarget
    ),
    SignatureHook::bind<FoxConsumableTickHook>(
        "EatCarriedItemGoal::tick",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 08 02 00 00 48 8D AC 24 80 00 00 00 48 C7 85 80 01 00 00 FE FF FF FF 48 89 CE 48 8B 49 30"_sig,
        sTickTarget
    ),
};
} // namespace

ll::Expected<> registerConsumableFoxHooks() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterConsumableFoxHooks() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
