#include "companion/component/behavior/Dye/DyeBehavior.h"

#include "companion/component/behavior/Dye/DyeRuntime.h"
#include "companion/component/types/DyeComponent.h"

#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

bool isStackDye(ItemStackBase const* stack) {
    if (!stack || stack->isNull() || !stack->mItem) return false;
    if (isDyeRuntimeEnabled() && DyeComponent::get(*stack)) return true;

    return stack->mItem->isDye();
}

ItemColor readStackDyeColor(ItemStackBase const* stack) {
    if (!stack || stack->isNull() || !stack->mItem) return ItemColor::Count;
    if (isDyeRuntimeEnabled()) {
        if (auto color = DyeComponent::get(*stack)) return *color;
    }

    return stack->mItem->getItemColor();
}

} // namespace companion
