#include "companion/component/behavior/Equippable/EquipmentValidation.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/inventory/network/ContainerScreenContext.h>
#include <mc/world/inventory/simulation/validation/HorseEquipContainerValidation.h>
#include <mc/world/inventory/simulation/validation/OffhandContainerValidation.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    EquippableOffhandValidationHook,
    ll::memory::HookPriority::Normal,
    OffhandContainerValidation,
    &OffhandContainerValidation::$isItemAllowedInSlot,
    bool,
    ContainerScreenContext const& context,
    int                           slot,
    ItemStackBase const&          item,
    int                           amount,
    bool                          isResult
) {
    if (auto allowed =
            EquipmentValidation::allowsItem(context, ContainerEnumName::OffhandContainer, slot, item, amount)) {
        return *allowed;
    }

    return origin(context, slot, item, amount, isResult);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    EquippableSaddleValidationHook,
    ll::memory::HookPriority::Normal,
    HorseEquipContainerValidation,
    &HorseEquipContainerValidation::$isItemAllowedInSlot,
    bool,
    ContainerScreenContext const& context,
    int                           slot,
    ItemStackBase const&          item,
    int                           amount,
    bool                          isResult
) {
    if (auto allowed =
            EquipmentValidation::allowsItem(context, ContainerEnumName::HorseEquipContainer, slot, item, amount)) {
        return *allowed && !mSaddleAllowedItems->empty();
    }

    return origin(context, slot, item, amount, isResult);
}

} // namespace companion
