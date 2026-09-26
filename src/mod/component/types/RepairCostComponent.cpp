#include "mod/component/types/RepairCostComponent.h"

#include "mod/component/util/NbtUtils.h"

#include <mc/world/item/ItemStackBase.h>

#include <limits>

namespace companion {

RepairCostComponent::RepairCostComponent() : IntRangeComponent(0, std::numeric_limits<int>::max()) {}

void RepairCostComponent::apply(ItemStackBase& stack, CompoundTagVariant const& value) const {
    ItemComponent::apply(stack, value);
    stack.setRepairCost(static_cast<int>(nbt::asInteger(value).value_or(0)));
}

void RepairCostComponent::remove(ItemStackBase& stack) const {
    ItemComponent::remove(stack);
    stack.setRepairCost(0);
}

std::optional<int> RepairCostComponent::get(ItemStackBase const& stack) {
    if (auto const val = readInt(stack, kId)) {
        return val;
    }

    int const cost = stack.getBaseRepairCost();
    return cost > 0 ? std::optional<int>(cost) : std::nullopt;
}

} // namespace companion
