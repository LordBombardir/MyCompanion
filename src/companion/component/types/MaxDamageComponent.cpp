#include "companion/component/types/MaxDamageComponent.h"

#include "companion/component/util/NbtUtils.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <mc/world/item/Item.h>

#include <algorithm>

namespace companion {

bool MaxDamageComponent::matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const {
    auto value = nbt::asInteger(expected);
    if (!value || stack.isNull() || !stack.mItem) return false;

    if (auto custom = get(stack)) return std::clamp(*custom, 1, 32767) == *value;

    ActiveItemStackGuard const guard(&stack);
    return stack.mItem->getMaxDamage() == *value;
}

} // namespace companion
