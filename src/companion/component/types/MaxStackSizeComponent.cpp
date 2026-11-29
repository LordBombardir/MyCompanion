#include "companion/component/types/MaxStackSizeComponent.h"

#include "companion/component/util/NbtUtils.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <mc/world/item/ItemStackBase.h>

#include <algorithm>

namespace companion {

std::optional<CompoundTagVariant> MaxStackSizeComponent::readValue(ItemStackBase const& stack) const {
    if (stack.isNull()) return std::nullopt;
    return CompoundTagVariant{IntTag{stack.getMaxStackSize()}};
}

bool MaxStackSizeComponent::matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const {
    auto value = nbt::asInteger(expected);
    if (!value || stack.isNull()) return false;

    if (auto custom = get(stack)) return std::clamp(*custom, 1, 99) == *value;

    ActiveItemStackGuard const guard(&stack);
    return stack.getMaxStackSize() == *value;
}

} // namespace companion
