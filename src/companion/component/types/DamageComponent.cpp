#include "companion/component/types/DamageComponent.h"

#include "companion/component/util/NbtUtils.h"

#include <mc/world/item/ItemStackBase.h>

#include <limits>

namespace companion {

DamageComponent::DamageComponent() : IntRangeComponent(0, std::numeric_limits<short>::max()) {}

void DamageComponent::apply(ItemStackBase& stack, CompoundTagVariant const& value) const {
    stack.setDamageValue(static_cast<short>(nbt::asInteger(value).value_or(0)));
}

void DamageComponent::remove(ItemStackBase& stack) const { stack.setDamageValue(0); }

} // namespace companion
