#include "companion/component/behavior/Consumable/ConsumableBehavior.h"
#include "companion/component/behavior/Food/FoodBehavior.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/FoodItemComponentLegacy.h>
#include <mc/world/item/components/FoodItemComponent.h>

#include <array>
#include <atomic>

namespace companion {
namespace {
void*            sFoodUseTarget = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

LL_AUTO_TYPE_INSTANCE_HOOK(
    LegacyFoodUseComponentHook,
    ll::memory::HookPriority::Normal,
    FoodItemComponentLegacy,
    &FoodItemComponentLegacy::$use,
    void,
    ItemOnUseResult& result,
    ItemStack&       item,
    Player&          player,
    HandSlot         hand
) {
    if (ConsumableBehavior::tryFoodUse(result, item, player, hand)) return;
    if (!FoodBehavior::tryStartUse(result, item, player, hand)) origin(result, item, player, hand);
}

LL_STATIC_HOOK(
    FoodUseComponentHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sFoodUseTarget),
    void,
    FoodItemComponent& component,
    ItemOnUseResult&   result,
    ItemStack&         item,
    Player&            player,
    HandSlot           hand
) {
    if (sEnabled
        && (ConsumableBehavior::tryFoodUse(result, item, player, hand)
            || FoodBehavior::tryStartUse(result, item, player, hand)))
        return;
    origin(component, result, item, player, hand);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for FoodItemComponent::use with HandSlot.
constexpr std::array kHooks{SignatureHook::bind<FoodUseComponentHook>(
    "FoodItemComponent::use",
    "41 56 56 57 55 53 48 83 EC 30 4C 89 CB 4C 89 C7 48 89 D6 49 89 CE 48 8B 05 ?? ?? ?? ?? 48 31 E0 48 89 44 24 28 4C 89 C1"_sig,
    sFoodUseTarget
)};
} // namespace

ll::Expected<> registerNativeFoodUseHook() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterNativeFoodUseHook() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
