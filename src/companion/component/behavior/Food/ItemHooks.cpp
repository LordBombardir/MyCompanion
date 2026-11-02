#include "companion/component/behavior/Food/FoodContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/components/ComponentItem.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemGetFoodComponentHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$getFood,
    IFoodItemComponent*
) {
    return FoodContext::adapt(*this, origin());
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentItemGetFoodComponentHook,
    ll::memory::HookPriority::Normal,
    ComponentItem,
    &ComponentItem::$getFood,
    IFoodItemComponent*
) {
    return FoodContext::adapt(*this, origin());
}

} // namespace companion
