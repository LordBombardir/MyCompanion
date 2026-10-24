#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/containers/SlotData.h>
#include <mc/world/containers/controllers/AutoPlaceItem.h>
#include <mc/world/containers/controllers/AutoPlaceResult.h>
#include <mc/world/containers/controllers/ItemTakeType.h>
#include <mc/world/containers/controllers/ItemTransferAmount.h>
#include <mc/world/containers/managers/controllers/ContainerManagerController.h>
#include <mc/world/containers/managers/controllers/ItemSpecialLocation.h>
#include <mc/world/containers/managers/controllers/ItemTransferType.h>
#include <mc/world/containers/managers/controllers/SelectedSlotInfo.h>
#include <mc/world/item/ItemStack.h>
#include <string>
#include <vector>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandleTakeAllHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handleTakeAll,
    bool,
    ::SlotData const& dstSlot,
    ::SlotData const& srcSlot
) {
    ItemStack   targetItem;
    auto const& srcItem = _getItem(srcSlot, true);
    if (!srcItem.isNull() && srcItem.mCount > 0) {
        targetItem = srcItem;
    } else {
        auto const& dstItem = _getItem(dstSlot, true);
        if (!dstItem.isNull() && dstItem.mCount > 0) {
            targetItem = dstItem;
        }
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(dstSlot, srcSlot);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerTransferHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::_transfer,
    bool,
    ItemTransferType   transferType,
    SlotData const&    dstSlot,
    SlotData const&    srcSlot,
    ItemTransferAmount transferAmount,
    bool               allowSwap,
    bool               allowVisualOnlySameItemSwap
) {
    ItemStack const            stack = _getItem(srcSlot, true);
    ActiveItemStackGuard const guard(!stack.isNull() ? &stack : nullptr);
    return origin(transferType, dstSlot, srcSlot, transferAmount, allowSwap, allowVisualOnlySameItemSwap);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerTransferSpecialHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::_transferSpecial,
    bool,
    SlotData const&     srcSlot,
    ItemTransferAmount  transferAmount,
    ItemSpecialLocation location
) {
    ItemStack const            stack = _getItem(srcSlot, true);
    ActiveItemStackGuard const guard(!stack.isNull() ? &stack : nullptr);
    return origin(srcSlot, transferAmount, location);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandlePlaceAllHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handlePlaceAll,
    bool,
    ::SelectedSlotInfo const& selected,
    ::SlotData const&         dstSlot
) {
    ItemStack   targetItem;
    auto const& srcItem = _getItem(selected.mSlot, true);
    if (!srcItem.isNull() && srcItem.mCount > 0) {
        targetItem = srcItem;
    } else {
        auto const& dstItem = _getItem(dstSlot, true);
        if (!dstItem.isNull() && dstItem.mCount > 0) {
            targetItem = dstItem;
        }
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(selected, dstSlot);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandleTakeAmountHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handleTakeAmount,
    bool,
    ::SlotData const& dstSlot,
    int               amount,
    ::SlotData const& srcSlot
) {
    ItemStack   targetItem;
    auto const& srcItem = _getItem(srcSlot, true);
    if (!srcItem.isNull() && srcItem.mCount > 0) {
        targetItem = srcItem;
    } else {
        auto const& dstItem = _getItem(dstSlot, true);
        if (!dstItem.isNull() && dstItem.mCount > 0) {
            targetItem = dstItem;
        }
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(dstSlot, amount, srcSlot);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandleTakeHalfHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handleTakeHalf,
    bool,
    ::SlotData const& dstSlot,
    ::SlotData const& srcSlot
) {
    ItemStack   targetItem;
    auto const& srcItem = _getItem(srcSlot, true);
    if (!srcItem.isNull() && srcItem.mCount > 0) {
        targetItem = srcItem;
    } else {
        auto const& dstItem = _getItem(dstSlot, true);
        if (!dstItem.isNull() && dstItem.mCount > 0) {
            targetItem = dstItem;
        }
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(dstSlot, srcSlot);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandlePlaceOneHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handlePlaceOne,
    bool,
    ::SlotData const& srcSlot,
    ::SlotData const& dstSlot
) {
    ItemStack   targetItem;
    auto const& srcItem = _getItem(srcSlot, true);
    if (!srcItem.isNull() && srcItem.mCount > 0) {
        targetItem = srcItem;
    } else {
        auto const& dstItem = _getItem(dstSlot, true);
        if (!dstItem.isNull() && dstItem.mCount > 0) {
            targetItem = dstItem;
        }
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(srcSlot, dstSlot);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandlePlaceAmountHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handlePlaceAmount,
    bool,
    ::SlotData const& srcSlot,
    int               amount,
    ::SlotData const& dstSlot
) {
    ItemStack   targetItem;
    auto const& srcItem = _getItem(srcSlot, true);
    if (!srcItem.isNull() && srcItem.mCount > 0) {
        targetItem = srcItem;
    } else {
        auto const& dstItem = _getItem(dstSlot, true);
        if (!dstItem.isNull() && dstItem.mCount > 0) {
            targetItem = dstItem;
        }
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(srcSlot, amount, dstSlot);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandleCoalesceHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handleCoalesce,
    bool,
    ::SlotData const&                   dstSlot,
    ::std::vector<::std::string> const& coalesceOrder,
    ::std::string const&                coalesceSrc
) {
    ItemStack   targetItem;
    auto const& dstItem = _getItem(dstSlot, true);
    if (!dstItem.isNull() && dstItem.mCount > 0) {
        targetItem = dstItem;
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(dstSlot, coalesceOrder, coalesceSrc);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandleAutoPlaceHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handleAutoPlace,
    int,
    ::SlotData const&                     srcSlot,
    int                                   amount,
    ::std::vector<::AutoPlaceItem> const& autoPlaceOrder,
    ::std::vector<::AutoPlaceResult>&     destinations
) {
    ItemStack   targetItem;
    auto const& srcItem = _getItem(srcSlot, true);
    if (!srcItem.isNull() && srcItem.mCount > 0) {
        targetItem = srcItem;
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(srcSlot, amount, autoPlaceOrder, destinations);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandleAutoPlaceStackHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handleAutoPlaceStack,
    int,
    ::SlotData const&                     srcSlot,
    ::ItemTakeType                        takeType,
    ::std::vector<::AutoPlaceItem> const& autoPlaceOrder,
    ::std::vector<::AutoPlaceResult>&     destinations
) {
    ItemStack   targetItem;
    auto const& srcItem = _getItem(srcSlot, true);
    if (!srcItem.isNull() && srcItem.mCount > 0) {
        targetItem = srcItem;
    }

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(srcSlot, takeType, autoPlaceOrder, destinations);
}

} // namespace companion
