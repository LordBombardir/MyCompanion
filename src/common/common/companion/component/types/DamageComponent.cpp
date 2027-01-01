#include "companion/component/types/DamageComponent.h"

#include "companion/component/util/NbtUtils.h"

#include <mc/world/item/ItemStackBase.h>

#include <limits>

namespace companion {

DamageComponent::DamageComponent() : IntRangeComponent(0, std::numeric_limits<short>::max()) {}

void DamageComponent::apply(ItemStackBase& stack, CompoundTagVariant const& value) const {
    stack.setDamageValue(static_cast<short>(nbt::asInteger(value).value_or(0)));
}

void DamageComponent::remove(ItemStackBase& stack) const {
    ItemComponent::remove(stack);
    stack.setDamageValue(0);
}

std::optional<int> DamageComponent::get(ItemStackBase const& stack) {
    if (stack.isDamageableItem() || (stack.mUserData && stack.mUserData->contains("Damage"))) {
        return static_cast<int>(stack.getDamageValue());
    }

    return std::nullopt;
}

std::optional<CompoundTagVariant> DamageComponent::readValue(ItemStackBase const& stack) const {
    if (auto damage = get(stack)) {
        return CompoundTagVariant{IntTag{*damage}};
    }

    return ItemComponent::readValue(stack);
}

bool DamageComponent::matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const {
    auto value = nbt::asInteger(expected);
    return value && stack.getDamageValue() == *value;
}

} // namespace companion
