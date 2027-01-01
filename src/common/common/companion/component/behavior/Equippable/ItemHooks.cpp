#include "companion/component/behavior/Equippable/EquippableBehavior.h"
#include "companion/component/behavior/Equippable/SlotUtils.h"
#include "companion/component/types/EquippableComponent.h"

#include <ll/api/memory/Hook.h>
#include <mc/deps/nbt/CompoundTag.h>
#include <mc/deps/shared_types/legacy/actor/ArmorSlot.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseGetArmorSlotHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::getArmorSlot,
    SharedTypes::Legacy::ArmorSlot
) {
    if (auto const eq = EquippableComponent::get(*this)) {
        if (auto const slot = toArmorSlot(eq->slot)) {
            return *slot;
        }
    }

    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseIsHumanoidWearableItemHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::isHumanoidWearableItem,
    bool
) {
    if (origin()) {
        return true;
    }

    if (auto const eq = EquippableComponent::get(*this)) {
        using SharedTypes::Legacy::EquipmentSlot;
        if (eq->slot == EquipmentSlot::Head || eq->slot == EquipmentSlot::Torso || eq->slot == EquipmentSlot::Legs
            || eq->slot == EquipmentSlot::Feet) {
            return true;
        }
    }

    return false;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseMatchesEitherWearableCaseHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::matchesEitherWearableCase,
    bool,
    CompoundTag const* userData
) {
    if (origin(userData)) {
        return true;
    }

    if (auto const eq = EquippableComponent::get(*this)) {
        return toArmorSlot(eq->slot).has_value();
    }

    return false;
}

} // namespace companion
