#include "companion/component/behavior/Equippable/EquipmentValidation.h"

#include "companion/component/behavior/Equippable/EquipmentAccess.h"
#include "companion/component/types/EquippableComponent.h"

#include <mc/world/actor/player/Player.h>
#include <mc/world/inventory/network/ContainerScreenContext.h>
#include <mc/world/item/HandSlot.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

std::optional<bool> EquipmentValidation::allowsItem(
    ContainerScreenContext const& context,
    ContainerEnumName             name,
    int                           slot,
    ItemStackBase const&          item,
    int                           amount
) {
    if (item.isNull() || item.mCount == 0) {
        return std::nullopt;
    }

    auto const eq = EquippableComponent::get(item);
    if (!eq) {
        return std::nullopt;
    }

    if (name == ContainerEnumName::OffhandContainer) {
        // The hand container stores mainhand at index 0 and offhand at index 1.
        return eq->slot == SharedTypes::Legacy::EquipmentSlot::Offhand && slot == static_cast<int>(HandSlot::Offhand)
            && amount > 0 && amount <= item.getMaxStackSize() && context.mPlayer
            && eq->canBeEquippedBy(*context.mPlayer);
    }

    if (name == ContainerEnumName::HorseEquipContainer && eq->slot == SharedTypes::Legacy::EquipmentSlot::Saddle) {
        auto* owner = EquipmentAccess::getOwner(context);
        return slot == 0 && amount == 1 && owner && EquipmentAccess::hasSaddleSlot(*owner)
            && eq->canBeEquippedBy(*owner);
    }

    return std::nullopt;
}

} // namespace companion
