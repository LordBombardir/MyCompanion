#include "companion/component/behavior/MaxStackSize/MaxStackSizeRuntime.h"
#include "companion/component/types/MaxStackSizeComponent.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <algorithm>
#include <ll/api/memory/Hook.h>
#include <mc/world/SimpleContainer.h>
#include <mc/world/actor/player/Inventory.h>
#include <mc/world/inventory/FillingContainer.h>
#include <mc/world/inventory/network/ContainerScreenContext.h>
#include <mc/world/inventory/network/ItemStackNetResult.h>
#include <mc/world/inventory/network/ItemStackRequestActionHandler.h>
#include <mc/world/inventory/network/ItemStackRequestActionTransferBase.h>
#include <mc/world/inventory/simulation/ContainerScreenRequestActionType.h>
#include <mc/world/inventory/simulation/ContainerScreenValidation.h>
#include <mc/world/inventory/simulation/ContainerValidationResult.h>
#include <mc/world/inventory/simulation/ContainerValidationSlotData.h>
#include <mc/world/inventory/simulation/ContainerValidationSlotInfo.h>
#include <mc/world/inventory/simulation/validation/ContainerValidationBase.h>
#include <mc/world/inventory/simulation/validation/DynamicContainerValidation.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

static std::optional<int> customAddCount(ItemStackBase const& item) {
    if (auto const size = MaxStackSizeComponent::get(item)) {
        return std::max(0, std::clamp(*size, 1, 99) - static_cast<int>(item.mCount));
    }

    if (gActiveItemStack) {
        if (auto const size = MaxStackSizeComponent::get(*gActiveItemStack)) {
            int const currentCount = !item.isNull() ? static_cast<int>(item.mCount) : 0;
            return std::max(0, std::clamp(*size, 1, 99) - currentCount);
        }
    }

    return std::nullopt;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerValidationBaseGetAvailableSetCountHook,
    ll::memory::HookPriority::Normal,
    ContainerValidationBase,
    &ContainerValidationBase::$getAvailableSetCount,
    int,
    int const              slot,
    ::ItemStackBase const& item
) {
    if (auto const size = MaxStackSizeComponent::get(item)) {
        return std::clamp(*size, 1, 99);
    }
    if (gActiveItemStack) {
        if (auto const size = MaxStackSizeComponent::get(*gActiveItemStack)) {
            return std::clamp(*size, 1, 99);
        }
    }

    return origin(slot, item);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerValidationBaseGetAllowedAddCountHook,
    ll::memory::HookPriority::Normal,
    ContainerValidationBase,
    &ContainerValidationBase::$getAllowedAddCount,
    int,
    ::ContainerScreenContext const& screenContext,
    ::ItemStackBase const&          itemInSlot
) {
    if (auto const count = customAddCount(itemInSlot)) return *count;
    return origin(screenContext, itemInSlot);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    DynamicContainerValidationGetAllowedAddCountHook,
    ll::memory::HookPriority::Normal,
    DynamicContainerValidation,
    &DynamicContainerValidation::$getAllowedAddCount,
    int,
    ::ContainerScreenContext const& screenContext,
    ::ItemStackBase const&          itemInSlot
) {
    if (auto const count = customAddCount(itemInSlot)) return *count;
    return origin(screenContext, itemInSlot);
}

} // namespace companion
