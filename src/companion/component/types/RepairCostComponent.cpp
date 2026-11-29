#include "companion/component/types/RepairCostComponent.h"

#include "companion/component/util/NbtUtils.h"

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

std::optional<int> RepairCostComponent::get(ItemStackBase const& stack) { return readInt(stack, kId); }

std::optional<CompoundTagVariant> RepairCostComponent::readValue(ItemStackBase const& stack) const {
    int const cost = stack.getBaseRepairCost();
    if (cost != 0 || read(stack, kId) || (stack.mUserData && stack.mUserData->contains("RepairCost"))) {
        return CompoundTagVariant{IntTag{cost}};
    }

    return std::nullopt;
}

bool RepairCostComponent::matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const {
    auto value = nbt::asInteger(expected);
    return value && stack.getBaseRepairCost() == *value;
}

} // namespace companion
