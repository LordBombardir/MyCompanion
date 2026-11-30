#include "companion/integration/inventory/ContainerTransferHooks.h"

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

namespace {

using namespace ll::memory_literals;

void* sTakeAllTarget     = nullptr;
void* sTransferTarget    = nullptr;
void* sSpecialTarget     = nullptr;
void* sPlaceAllTarget    = nullptr;
void* sTakeAmountTarget  = nullptr;
void* sTakeHalfTarget    = nullptr;
void* sPlaceOneTarget    = nullptr;
void* sPlaceAmountTarget = nullptr;
void* sCoalesceTarget    = nullptr;

using SlotItemGetter = ItemStack const& (*)(ContainerManagerController const&, SlotData const&, bool);

// TODO: Request MCAPI for ContainerManagerController::_getItem and its transfer methods.
SlotItemGetter slotItemGetter() {
    static auto const getter = reinterpret_cast<SlotItemGetter>(
        "55 56 57 48 83 EC 50 48 8D 6C 24 50 48 C7 45 F8 FE FF FF FF 48 89 D6 48 8D 55 D0 49 89 F0"_sig.resolve()
    );
    return getter;
}

ItemStack transferTemplate(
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

} // namespace

LL_STATIC_HOOK(
    ContainerManagerControllerHandleTakeAllHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sTakeAllTarget),
    bool,
    ContainerManagerController& controller,
    ::SlotData const&           dstSlot,
    ::SlotData const&           srcSlot
) {
    ItemStack const            targetItem = transferTemplate(controller, srcSlot, &dstSlot);
    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(controller, dstSlot, srcSlot);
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

LL_STATIC_HOOK(
    ContainerManagerControllerTransferSpecialHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSpecialTarget),
    bool,
    ContainerManagerController& controller,
    SlotData const&             srcSlot,
    ItemTransferAmount          transferAmount,
    ItemSpecialLocation         location
) {
    auto const                 getter = slotItemGetter();
    ItemStack const            stack  = getter ? getter(controller, srcSlot, true) : ItemStack{};
    ActiveItemStackGuard const guard(!stack.isNull() ? &stack : nullptr);
    return origin(controller, srcSlot, transferAmount, location);
}

LL_STATIC_HOOK(
    ContainerManagerControllerHandlePlaceAllHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sPlaceAllTarget),
    bool,
    ContainerManagerController& controller,
    ::SelectedSlotInfo const&   selected,
    ::SlotData const&           dstSlot
) {
    ItemStack const            targetItem = transferTemplate(controller, selected.mSlot, &dstSlot);
    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(controller, selected, dstSlot);
}

LL_STATIC_HOOK(
    ContainerManagerControllerHandleTakeAmountHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sTakeAmountTarget),
    bool,
    ContainerManagerController& controller,
    ::SlotData const&           dstSlot,
    int                         amount,
    ::SlotData const&           srcSlot
) {
    ItemStack const            targetItem = transferTemplate(controller, srcSlot, &dstSlot);
    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(controller, dstSlot, amount, srcSlot);
}

LL_STATIC_HOOK(
    ContainerManagerControllerHandleTakeHalfHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sTakeHalfTarget),
    bool,
    ContainerManagerController& controller,
    ::SlotData const&           dstSlot,
    ::SlotData const&           srcSlot
) {
    ItemStack const            targetItem = transferTemplate(controller, srcSlot, &dstSlot);
    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(controller, dstSlot, srcSlot);
}

LL_STATIC_HOOK(
    ContainerManagerControllerHandlePlaceOneHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sPlaceOneTarget),
    bool,
    ContainerManagerController& controller,
    ::SlotData const&           srcSlot,
    ::SlotData const&           dstSlot
) {
    ItemStack const            targetItem = transferTemplate(controller, srcSlot, &dstSlot);
    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(controller, srcSlot, dstSlot);
}

LL_STATIC_HOOK(
    ContainerManagerControllerHandlePlaceAmountHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sPlaceAmountTarget),
    bool,
    ContainerManagerController& controller,
    ::SlotData const&           srcSlot,
    int                         amount,
    ::SlotData const&           dstSlot
) {
    ItemStack const            targetItem = transferTemplate(controller, srcSlot, &dstSlot);
    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(controller, srcSlot, amount, dstSlot);
}

LL_STATIC_HOOK(
    ContainerManagerControllerHandleCoalesceHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sCoalesceTarget),
    bool,
    ContainerManagerController&         controller,
    ::SlotData const&                   dstSlot,
    ::std::vector<::std::string> const& coalesceOrder,
    ::std::string const&                coalesceSrc
) {
    ItemStack const            targetItem = transferTemplate(controller, dstSlot);
    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(controller, dstSlot, coalesceOrder, coalesceSrc);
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

namespace {
constexpr std::array kHooks{
    SignatureHook::bind<ContainerManagerControllerHandleTakeAllHook>(
        "ContainerManagerController::handleTakeAll",
        "55 41 56 56 57 53 48 81 EC A0 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 18 FE FF FF FF 4D 89 C1"_sig,
        sTakeAllTarget
    ),
    SignatureHook::bind<ContainerManagerControllerTransferHook>(
        "ContainerManagerController::_transfer",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC F8 02 00 00 48 8D AC 24 80 00 00 00 48 C7 85 70 02 00 00 FE FF FF FF 4C 89 CE 4C 89 C3"_sig,
        sTransferTarget
    ),
    SignatureHook::bind<ContainerManagerControllerTransferSpecialHook>(
        "ContainerManagerController::_transferSpecial",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC F8 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 70 01 00 00 FE FF FF FF 48 89 CB"_sig,
        sSpecialTarget
    ),
    SignatureHook::bind<ContainerManagerControllerHandlePlaceAllHook>(
        "ContainerManagerController::handlePlaceAll",
        "55 41 56 56 57 53 48 81 EC E0 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 58 FE FF FF FF 48 89 CE 48 83 B9 A0 00 00 00 00"_sig,
        sPlaceAllTarget
    ),
    SignatureHook::bind<ContainerManagerControllerHandleTakeAmountHook>(
        "ContainerManagerController::handleTakeAmount",
        "55 41 57 41 56 56 57 53 48 81 EC A8 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 20 FE FF FF FF 44 89 C6"_sig,
        sTakeAmountTarget
    ),
    SignatureHook::bind<ContainerManagerControllerHandleTakeHalfHook>(
        "ContainerManagerController::handleTakeHalf",
        "55 41 56 56 57 53 48 81 EC B0 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 28 FE FF FF FF 4D 89 C1"_sig,
        sTakeHalfTarget
    ),
    SignatureHook::bind<ContainerManagerControllerHandlePlaceOneHook>(
        "ContainerManagerController::handlePlaceOne",
        "55 41 56 56 57 53 48 81 EC B0 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 28 FE FF FF FF 49 89 D1"_sig,
        sPlaceOneTarget
    ),
    SignatureHook::bind<ContainerManagerControllerHandlePlaceAmountHook>(
        "ContainerManagerController::handlePlaceAmount",
        "55 41 57 41 56 56 57 53 48 81 EC A8 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 20 FE FF FF FF 4C 89 CF 44 89 C6"_sig,
        sPlaceAmountTarget
    ),
    SignatureHook::bind<ContainerManagerControllerHandleCoalesceHook>(
        "ContainerManagerController::handleCoalesce",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 78 01 00 00 48 8D AC 24 80 00 00 00 0F 29 B5 E0 00 00 00 48 C7 85 D8 00 00 00 FE FF FF FF 48 89 D7 49 89 CF"_sig,
        sCoalesceTarget
    ),
};
} // namespace

ll::Expected<> registerContainerTransferHooks() {
    if (!slotItemGetter()) return ll::makeStringError("ContainerManagerController::_getItem signature not found");
    return installSignatureHooks(kHooks);
}

void unregisterContainerTransferHooks() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
