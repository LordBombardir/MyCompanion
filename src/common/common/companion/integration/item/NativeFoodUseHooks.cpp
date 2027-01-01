#include "companion/component/behavior/Consumable/ConsumableBehavior.h"
#include "companion/component/behavior/Food/FoodBehavior.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/FoodItemComponentLegacy.h>
#include <mc/world/item/components/FoodItemComponent.h>

namespace companion {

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

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoodUseComponentHook,
    ll::memory::HookPriority::Normal,
    FoodItemComponent,
    &FoodItemComponent::$use,
    void,
    ItemOnUseResult& result,
    ItemStack&       item,
    Player&          player,
    HandSlot         hand
) {
    if (ConsumableBehavior::tryFoodUse(result, item, player, hand)) return;
    if (!FoodBehavior::tryStartUse(result, item, player, hand)) origin(result, item, player, hand);
}

} // namespace companion
