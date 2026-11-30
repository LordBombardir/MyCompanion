#include "companion/component/behavior/MaxStackSize/ContainerStackLimitGuard.h"
#include "companion/component/behavior/MaxStackSize/MaxStackSizeRuntime.h"
#include "companion/component/types/MaxStackSizeComponent.h"
#include "companion/runtime/SignatureHooks.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <ll/api/memory/Hook.h>
#include <mc/world/SimpleContainer.h>
#include <mc/world/actor/player/Inventory.h>
#include <mc/world/inventory/FillingContainer.h>
#include <mc/world/inventory/network/ContainerScreenContext.h>
#include <mc/world/inventory/network/ItemStackNetResult.h>
#include <mc/world/inventory/network/ItemStackRequestActionHandler.h>
#include <mc/world/inventory/network/ItemStackRequestActionTransferBase.h>
#include <mc/world/inventory/network/ItemStackRequestHandlerSlotInfo.h>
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
namespace {
void*            sSetItemTarget = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

LL_STATIC_HOOK(
    SimpleContainerSetItemHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSetItemTarget),
    void,
    SimpleContainer& container,
    int              slot,
    ItemStack const& item
) {
    auto const size = sEnabled ? MaxStackSizeComponent::get(item) : std::nullopt;
    if (size && *size > 64 && item.mCount > 64 && container.getMaxStackSize() == 64) {
        ContainerStackLimitGuard const limitGuard(item);
        ActiveItemStackGuard const     stackGuard(&item);

        origin(container, slot, item);
        return;
    }

    origin(container, slot, item);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for SimpleContainer::setItem.
constexpr std::array kHooks{SignatureHook::bind<SimpleContainerSetItemHook>(
    "SimpleContainer::setItem",
    "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC D8 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 50 FE FF FF FF 85 D2 0F 88 ?? ?? ?? ?? 89 D6"_sig,
    sSetItemTarget
)};
} // namespace

ll::Expected<> registerMaxStackContainerHooks() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterMaxStackContainerHooks() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    FillingContainerGetSlotWithRemainingSpaceHook,
    ll::memory::HookPriority::Normal,
    FillingContainer,
    &FillingContainer::_getSlotWithRemainingSpace,
    int,
    ItemStack const& newItem
) {
    if (auto const size = MaxStackSizeComponent::get(newItem)) {
        int const maxStack = std::clamp(*size, 1, 99);
        if (maxStack <= 1) {
            return -1;
        }

        int const count = getContainerSize();
        for (int i = 0; i < count; ++i) {
            auto const& slotItem = getItem(i);
            if (slotItem.isNull() || slotItem.mCount <= 0) {
                continue;
            }
            if (slotItem.mCount >= maxStack) {
                continue;
            }
            if (!slotItem.isStackable(newItem)) {
                continue;
            }

            return i;
        }

        return -1;
    }

    return origin(newItem);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    FillingContainerAddResourceHook,
    ll::memory::HookPriority::Normal,
    FillingContainer,
    &FillingContainer::_addResource,
    int,
    ItemStack const& item
) {
    ActiveItemStackGuard const guard(&item);

    if (auto const size = MaxStackSizeComponent::get(item)) {
        int const maxStack  = std::clamp(*size, 1, 99);
        int       remaining = static_cast<int>(item.mCount);
        int const totalSize = getContainerSize();

        if (maxStack > 1) {
            while (remaining > 0) {
                int const slot = _getSlotWithRemainingSpace(item);
                if (slot < 0 || slot >= totalSize) {
                    break;
                }

                auto const& existing = getItem(slot);

                int const space = maxStack - static_cast<int>(existing.mCount);
                if (space <= 0) {
                    break;
                }

                int const toAdd   = std::min(remaining, space);
                ItemStack updated = existing;

                updated.mCount += static_cast<uchar>(toAdd);
                setItem(slot, updated);
                remaining -= toAdd;
            }
        }

        while (remaining > 0) {
            int emptySlot = -1;
            for (int i = 0; i < totalSize; ++i) {
                auto const& slotItem = getItem(i);
                if (slotItem.isNull() || slotItem.mCount <= 0) {
                    emptySlot = i;
                    break;
                }
            }

            if (emptySlot == -1) {
                break;
            }

            int const toAdd    = std::min(remaining, maxStack);
            ItemStack newStack = item;

            newStack.mCount = static_cast<uchar>(toAdd);
            setItem(emptySlot, newStack);
            remaining -= toAdd;
        }

        return remaining;
    }

    return origin(item);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    FillingContainerAddHook,
    ll::memory::HookPriority::Normal,
    FillingContainer,
    &FillingContainer::$add,
    bool,
    ItemStack& item
) {
    ActiveItemStackGuard const guard(&item);
    return origin(item);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    InventoryAddHook,
    ll::memory::HookPriority::Normal,
    Inventory,
    &Inventory::$add,
    bool,
    ItemStack& item
) {
    ActiveItemStackGuard const guard(&item);
    return origin(item);
}

} // namespace companion
