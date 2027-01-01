#include "companion/integration/inventory/ContainerTransferHooks.h"

#include "companion/Main.h"
#include "companion/runtime/SignatureHooks.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <array>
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

using ll::memory_literals::operator""_sig;

static void* sTransferTarget = nullptr;

using ContainerSlotItemGetter = ItemStack const& (*)(ContainerManagerController const&, SlotData const&, bool);

// TODO: Request MCAPI for ContainerManagerController::_getItem and ContainerManagerController::_transfer.
static ContainerSlotItemGetter slotItemGetter() {
    static auto const getter = reinterpret_cast<ContainerSlotItemGetter>(
        "55 56 57 48 83 EC 50 48 8D 6C 24 50 48 C7 45 F8 FE FF FF FF 48 89 D6 48 8D 55 D0 49 89 F0"_sig.resolve()
    );
    return getter;
}

static ItemStack transferTemplate(
    ContainerManagerController const& controller,
    SlotData const&                   source,
    SlotData const*                   fallback = nullptr
) {
    auto const getter = slotItemGetter();
    if (!getter) return {};

    auto const& item = getter(controller, source, true);
    if (!item.isNull() && item.mCount > 0) return item;
    if (fallback) {
        auto const& alternate = getter(controller, *fallback, true);
        if (!alternate.isNull() && alternate.mCount > 0) return alternate;
    }
    return {};
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerManagerControllerHandleTakeAllHook,
    ll::memory::HookPriority::Normal,
    ContainerManagerController,
    &ContainerManagerController::$handleTakeAll,
    bool,
    ::SlotData const& dstSlot,
    ::SlotData const& srcSlot
) {
    ItemStack const            targetItem = transferTemplate(*this, srcSlot, &dstSlot);
    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(dstSlot, srcSlot);
}

LL_STATIC_HOOK(
    ContainerManagerControllerTransferHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sTransferTarget),
    bool,
    ContainerManagerController& controller,
    ItemTransferType            transferType,
    SlotData const&             dstSlot,
    SlotData const&             srcSlot,
    ItemTransferAmount          transferAmount,
    bool                        allowSwap,
    bool                        allowVisualOnlySameItemSwap
) {
    auto const                 getter = slotItemGetter();
    ItemStack const            stack  = getter ? getter(controller, srcSlot, true) : ItemStack{};
    ActiveItemStackGuard const guard(!stack.isNull() ? &stack : nullptr);
    return origin(controller, transferType, dstSlot, srcSlot, transferAmount, allowSwap, allowVisualOnlySameItemSwap);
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
    auto const                 getter = slotItemGetter();
    ItemStack const            stack  = getter ? getter(*this, srcSlot, true) : ItemStack{};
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
    ItemStack const            targetItem = transferTemplate(*this, selected.mSlot, &dstSlot);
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
    ItemStack const            targetItem = transferTemplate(*this, srcSlot, &dstSlot);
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
    ItemStack const            targetItem = transferTemplate(*this, srcSlot, &dstSlot);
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
    ItemStack const            targetItem = transferTemplate(*this, srcSlot, &dstSlot);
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
    ItemStack const            targetItem = transferTemplate(*this, srcSlot, &dstSlot);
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
    ItemStack const            targetItem = transferTemplate(*this, dstSlot);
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
    ItemStack const            targetItem = transferTemplate(*this, srcSlot);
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
    ItemStack const            targetItem = transferTemplate(*this, srcSlot);
    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(srcSlot, takeType, autoPlaceOrder, destinations);
}

static constexpr std::array ContainerTransferHooks{
    SignatureHook::bind<ContainerManagerControllerTransferHook>(
        "ContainerManagerController::_transfer",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC F8 02 00 00 48 8D AC 24 80 00 00 00 48 C7 85 70 02 00 00 FE FF FF FF 4C 89 CE 4C 89 C3"_sig,
        sTransferTarget
    ),
};

ll::Expected<> registerContainerTransferHooks() {
    if (!slotItemGetter()) return ll::makeStringError("ContainerManagerController::_getItem signature not found");
    return installSignatureHooks(ContainerTransferHooks);
}

void unregisterContainerTransferHooks() {
    if (!removeSignatureHooks(ContainerTransferHooks)) {
        Main::getInstance().getSelf().getLogger().warn("Could not remove container transfer hooks");
    }
}

} // namespace companion
