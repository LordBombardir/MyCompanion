#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/SimpleContainer.h>
#include <mc/world/SimpleSparseContainer.h>
#include <mc/world/actor/player/Inventory.h>
#include <mc/world/inventory/FillingContainer.h>
#include <mc/world/inventory/network/ContainerScreenContext.h>
#include <mc/world/inventory/network/ItemStackNetResult.h>
#include <mc/world/inventory/network/ItemStackRequestActionHandler.h>
#include <mc/world/inventory/network/ItemStackRequestActionTransferBase.h>
#include <mc/world/inventory/network/ItemStackRequestHandlerSlotInfo.h>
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

namespace companion {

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

} // namespace companion
