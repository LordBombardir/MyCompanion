#include "companion/hook/ContainerHooks.h"
#include "companion/component/types/EquippableComponent.h"
#include "companion/component/types/MaxStackSizeComponent.h"
#include "companion/hook/ActiveItemStackGuard.h"
#include "companion/hook/ContainerStackLimitGuard.h"

#include <ll/api/memory/Hook.h>
#include <ll/api/memory/Signature.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <mc/deps/core/utility/ReadOnlyBinaryStream.h>
#include <mc/world/SimpleContainer.h>
#include <mc/world/SimpleSparseContainer.h>
#include <mc/world/actor/player/Inventory.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/containers/ContainerEnumName.h>
#include <mc/world/containers/FullContainerName.h>
#include <mc/world/containers/controllers/ItemAddType.h>
#include <mc/world/containers/controllers/ItemSetType.h>
#include <mc/world/inventory/FillingContainer.h>
#include <mc/world/inventory/network/ContainerScreenContext.h>
#include <mc/world/inventory/network/ItemStackNetResult.h>
#include <mc/world/inventory/network/ItemStackRequestActionHandler.h>
#include <mc/world/inventory/network/ItemStackRequestActionTransferBase.h>
#include <mc/world/inventory/network/ItemStackRequestHandlerSlotInfo.h>
#include <mc/world/inventory/network/ItemStackRequestSlotInfo.h>
#include <mc/world/inventory/network/SparseContainer.h>
#include <mc/world/inventory/simulation/ContainerScreenRequestActionType.h>
#include <mc/world/inventory/simulation/ContainerScreenValidation.h>
#include <mc/world/inventory/simulation/ContainerValidationOperation.h>
#include <mc/world/inventory/simulation/ContainerValidationResult.h>
#include <mc/world/inventory/simulation/ContainerValidationSlotData.h>
#include <mc/world/inventory/simulation/ContainerValidationSlotInfo.h>
#include <mc/world/inventory/simulation/validation/ContainerValidationBase.h>
#include <mc/world/inventory/simulation/validation/DynamicContainerValidation.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/ItemStackBase.h>

#include <algorithm>

namespace companion {

namespace {

[[maybe_unused]] bool isEquipmentContainer(ContainerEnumName name) {
    return name == ContainerEnumName::ArmorContainer || name == ContainerEnumName::OffhandContainer;
}

uint8_t* sTransferActionPatchAddr = nullptr;
uint8_t  sOriginalByte1           = 0;
uint8_t  sOriginalByte6           = 0;
bool     sIsTransferActionPatched = false;

} // namespace

// ============================================================================
// SparseContainer hooks (direct inventory transactions, network sync, client-side UI prediction)
// ============================================================================

#ifdef LL_PLAT_C
LL_AUTO_TYPE_INSTANCE_HOOK(
    SparseContainerCanSetHook,
    ll::memory::HookPriority::Normal,
    SparseContainer,
    &SparseContainer::canSet,
    ItemSetType,
    ContainerScreenContext const& context,
    FullContainerName const&      name,
    int                           slot,
    ItemStackBase const&          item,
    int                           amount
) {
    if (isEquipmentContainer(name.mName)) {
        if (!item.isNull() && item.mCount > 0) {
            if (auto const eq = EquippableComponent::get(item)) {
                if (context.mPlayer && !eq->canBeEquippedBy(*context.mPlayer)) {
                    return ItemSetType::None;
                }
            }
        }
    }

    return origin(context, name, slot, item, amount);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    SparseContainerCanAddHook,
    ll::memory::HookPriority::Normal,
    SparseContainer,
    &SparseContainer::canAdd,
    ItemAddType,
    ContainerScreenContext const& context,
    FullContainerName const&      openContainerNetId,
    int                           slot,
    ItemStackBase const&          item,
    int                           amount
) {
    if (isEquipmentContainer(openContainerNetId.mName)) {
        if (!item.isNull() && item.mCount > 0) {
            if (auto const eq = EquippableComponent::get(item)) {
                if (context.mPlayer && !eq->canBeEquippedBy(*context.mPlayer)) {
                    return ItemAddType::None;
                }
            }
        }
    }

    return origin(context, openContainerNetId, slot, item, amount);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    SparseContainerGetAvailableSetCountHook,
    ll::memory::HookPriority::Normal,
    SparseContainer,
    &SparseContainer::getAvailableSetCount,
    int,
    ContainerScreenContext const& context,
    FullContainerName const&      name,
    int                           slot,
    ItemStackBase const&          item
) {
    if (isEquipmentContainer(name.mName)) {
        if (!item.isNull() && item.mCount > 0) {
            if (auto const eq = EquippableComponent::get(item)) {
                if (context.mPlayer && !eq->canBeEquippedBy(*context.mPlayer)) {
                    return 0;
                }
            }
        }

        return origin(context, name, slot, item);
    }

    if (auto const size = MaxStackSizeComponent::get(item)) {
        return std::clamp(*size, 1, 99);
    }

    return origin(context, name, slot, item);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    SparseContainerGetAvailableAddCountHook,
    ll::memory::HookPriority::Normal,
    SparseContainer,
    &SparseContainer::_getAvailableAddCount,
    int,
    ::ContainerScreenContext const& context,
    ::ContainerEnumName             name,
    ::ItemStack const&              itemInSlot
) {
    if (auto const size = MaxStackSizeComponent::get(itemInSlot)) {
        int const maxStack = std::clamp(*size, 1, 99);
        return std::max(0, maxStack - static_cast<int>(itemInSlot.mCount));
    }

    return origin(context, name, itemInSlot);
}
#endif


// ============================================================================
// Container simulation validation hooks (server and predicted client)
// ============================================================================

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
    if (auto const size = MaxStackSizeComponent::get(itemInSlot)) {
        int const maxStack = std::clamp(*size, 1, 99);
        return std::max(0, maxStack - static_cast<int>(itemInSlot.mCount));
    }

    if (gActiveItemStack) {
        if (auto const size = MaxStackSizeComponent::get(*gActiveItemStack)) {
            int const maxStack     = std::clamp(*size, 1, 99);
            int const currentCount = !itemInSlot.isNull() ? static_cast<int>(itemInSlot.mCount) : 0;
            return std::max(0, maxStack - currentCount);
        }
    }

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
    if (auto const size = MaxStackSizeComponent::get(itemInSlot)) {
        int const maxStack = std::clamp(*size, 1, 99);
        return std::max(0, maxStack - static_cast<int>(itemInSlot.mCount));
    }

    if (gActiveItemStack) {
        if (auto const size = MaxStackSizeComponent::get(*gActiveItemStack)) {
            int const maxStack     = std::clamp(*size, 1, 99);
            int const currentCount = !itemInSlot.isNull() ? static_cast<int>(itemInSlot.mCount) : 0;
            return std::max(0, maxStack - currentCount);
        }
    }

    return origin(screenContext, itemInSlot);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerScreenValidationTrySwapHook,
    ll::memory::HookPriority::Normal,
    ContainerScreenValidation,
    &ContainerScreenValidation::trySwap,
    ::ContainerValidationResult,
    ::ContainerValidationSlotData const& srcSlotData,
    ::ContainerValidationSlotData const& dstSlotData
) {
    ItemStack targetItem;

    auto        srcInfo      = _createContainerValidatorSlotInfo(srcSlotData);
    auto const& srcContainer = srcInfo.mContainer.get();

    if (srcContainer && srcInfo.mSlotData->mSlotIndex >= 0) {
        auto const& item = srcContainer->getItem(srcInfo.mSlotData->mSlotIndex);
        if (!item.isNull() && item.mCount > 0) {
            targetItem = item;
        }
    }

    if (targetItem.isNull()) {
        auto        dstInfo      = _createContainerValidatorSlotInfo(dstSlotData);
        auto const& dstContainer = dstInfo.mContainer.get();
        if (dstContainer && dstInfo.mSlotData->mSlotIndex >= 0) {
            auto const& item = dstContainer->getItem(dstInfo.mSlotData->mSlotIndex);
            if (!item.isNull() && item.mCount > 0) {
                targetItem = item;
            }
        }
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(srcSlotData, dstSlotData);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerScreenValidationTrySetItemHook,
    ll::memory::HookPriority::Normal,
    ContainerScreenValidation,
    &ContainerScreenValidation::_trySetItem,
    int,
    ::ContainerValidationSlotInfo& slotInfo,
    ::ItemStack const&             stack,
    bool                           isWholeStackTransfer,
    bool                           isCheckOnly,
    bool                           forceIgnoreCapacity
) {
    ActiveItemStackGuard const guard(!stack.isNull() ? &stack : nullptr);
    return origin(slotInfo, stack, isWholeStackTransfer, isCheckOnly, forceIgnoreCapacity);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerScreenValidationTryTransferHook,
    ll::memory::HookPriority::Normal,
    ContainerScreenValidation,
    &ContainerScreenValidation::tryTransfer,
    ::ContainerValidationResult,
    ::ContainerValidationSlotData const& srcSlotData,
    ::ContainerValidationSlotData const& dstSlotData,
    int                                  transferAmount,
    bool                                 isAllowingPartialTransfer
) {
    ItemStack targetItem;
    auto      srcInfo = _createContainerValidatorSlotInfo(srcSlotData);

    auto const& srcContainer = srcInfo.mContainer.get();
    if (srcContainer && srcInfo.mSlotData->mSlotIndex >= 0) {
        auto const& item = srcContainer->getItem(srcInfo.mSlotData->mSlotIndex);
        if (!item.isNull() && item.mCount > 0) {
            targetItem = item;
        }
    }

    if (targetItem.isNull()) {
        auto        dstInfo      = _createContainerValidatorSlotInfo(dstSlotData);
        auto const& dstContainer = dstInfo.mContainer.get();

        if (dstContainer && dstInfo.mSlotData->mSlotIndex >= 0) {
            auto const& item = dstContainer->getItem(dstInfo.mSlotData->mSlotIndex);
            if (!item.isNull() && item.mCount > 0) {
                targetItem = item;
            }
        }
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(srcSlotData, dstSlotData, transferAmount, isAllowingPartialTransfer);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerScreenValidationTryTransferSpecialHook,
    ll::memory::HookPriority::Normal,
    ContainerScreenValidation,
    &ContainerScreenValidation::_tryTransferSpecial,
    ::ContainerValidationResult,
    ::ContainerValidationSlotData const& srcSlotData,
    int                                  transferAmount,
    ::ContainerScreenRequestActionType   actionType
) {
    ItemStack   targetItem;
    auto        srcInfo      = _createContainerValidatorSlotInfo(srcSlotData);
    auto const& srcContainer = srcInfo.mContainer.get();

    if (srcContainer && srcInfo.mSlotData->mSlotIndex >= 0) {
        auto const& item = srcContainer->getItem(srcInfo.mSlotData->mSlotIndex);
        if (!item.isNull() && item.mCount > 0) {
            targetItem = item;
        }
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(srcSlotData, transferAmount, actionType);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackRequestActionHandlerHandleTransferHook,
    ll::memory::HookPriority::Normal,
    ItemStackRequestActionHandler,
    &ItemStackRequestActionHandler::_handleTransfer,
    ::ItemStackNetResult,
    ::ItemStackRequestActionTransferBase const& requestAction,
#ifdef LL_PLAT_S
    bool isSrcHintSlot,
    bool isDstHintSlot,
    bool isSwap
#else
    bool const isSrcHintSlot,
    bool const isDstHintSlot,
    bool const isSwap
#endif
) {
    ItemStack targetItem;

    auto srcInfo = _validateRequestSlot(requestAction.mSrc, true, isSrcHintSlot);
    if (!srcInfo.mOldItem.isNull() && srcInfo.mOldItem.mCount > 0) {
        targetItem = srcInfo.mOldItem;
    } else {
        auto dstInfo = _validateRequestSlot(requestAction.mDst, false, isDstHintSlot);
        if (!dstInfo.mOldItem.isNull() && dstInfo.mOldItem.mCount > 0) {
            targetItem = dstInfo.mOldItem;
        }
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(requestAction, isSrcHintSlot, isDstHintSlot, isSwap);
}


// ============================================================================
// FillingContainer hooks (player inventory, chests, barrels, hoppers, etc.)
// ============================================================================

LL_AUTO_TYPE_INSTANCE_HOOK(
    SimpleContainerSetItemHook,
    ll::memory::HookPriority::Normal,
    SimpleContainer,
    &SimpleContainer::$setItem,
    void,
    int              slot,
    ItemStack const& item
) {
    auto const size = MaxStackSizeComponent::get(item);
    if (size && *size > 64 && item.mCount > 64 && getMaxStackSize() == 64) {
        ContainerStackLimitGuard const limitGuard(item);
        ActiveItemStackGuard const     stackGuard(&item);

        origin(slot, item);
        return;
    }

    origin(slot, item);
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

// ============================================================================
// Network packet deserialization patch (ItemStackRequestActionTransferBase::_read)
// ============================================================================

ll::Expected<> applyTransferActionPatch() {
    using namespace ll::memory_literals;

    if (sIsTransferActionPatched) {
        return {};
    }

    // Pattern in ItemStackRequestActionTransferBase::_read:
    // 04 BF 41 B6 01 3C BF 0F 87
    // add al, -65; mov r14b, 1; cmp al, -65; ja error
    void* checkAddr = "04 BF 41 B6 01 3C BF 0F 87"_sig.resolve();
    if (!checkAddr) {
        return ll::makeStringError("Transfer action amount validation signature not found; stacks above 64 are unsafe");
    }

    auto* bytes = reinterpret_cast<uint8_t*>(checkAddr);

    DWORD oldProtect = 0;
    if (!VirtualProtect(bytes, 9, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        return ll::makeStringError("VirtualProtect failed when patching transfer action validation");
    }

    sOriginalByte1           = bytes[1]; // 0xBF (-65)
    sOriginalByte6           = bytes[6]; // 0xBF (-65)
    sTransferActionPatchAddr = bytes;

    bytes[1] = 0x9C; // -100 (allows 1..99)
    bytes[6] = 0x9C;

    VirtualProtect(bytes, 9, oldProtect, &oldProtect);
    FlushInstructionCache(GetCurrentProcess(), bytes, 9);

    sIsTransferActionPatched = true;
    return {};
}

void restoreTransferActionPatch() {
    if (!sIsTransferActionPatched || !sTransferActionPatchAddr) {
        return;
    }

    DWORD oldProtect = 0;
    if (VirtualProtect(sTransferActionPatchAddr, 9, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        sTransferActionPatchAddr[1] = sOriginalByte1;
        sTransferActionPatchAddr[6] = sOriginalByte6;

        VirtualProtect(sTransferActionPatchAddr, 9, oldProtect, &oldProtect);
        FlushInstructionCache(GetCurrentProcess(), sTransferActionPatchAddr, 9);
    }

    sIsTransferActionPatched = false;
}

} // namespace companion
