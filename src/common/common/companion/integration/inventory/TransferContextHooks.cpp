#include "companion/integration/inventory/TransferContextHooks.h"

#include "companion/Main.h"
#include "companion/runtime/SignatureHooks.h"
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

#include <array>
#include <atomic>
#include <cstddef>
#include <memory>

namespace companion {

#ifdef LL_PLAT_C
static void* sSlotInfoTarget = nullptr;
#endif
static void*            sSpecialTransferTarget = nullptr;
static std::atomic_bool sEnabled{false};

static ItemStack getSlotStack(ContainerValidationSlotInfo const& info) {
    auto const& container = info.mContainer.get();
    int const   slot      = info.mSlotData->mSlotIndex;
    if (container && slot >= 0 && slot < container->getContainerSize()) {
        auto const& item = container->getItem(slot);
        if (!item.isNull() && item.mCount > 0) return item;
    }

    return {};
}

static ItemStack getTransferStack(ContainerScreenValidation& validation, ContainerValidationSlotData const& data) {
#ifdef LL_PLAT_C
    if (!sSlotInfoTarget) return {};

    using ResolveSlot = ContainerValidationSlotInfo* (*)(ContainerScreenValidation&,
                                                         ContainerValidationSlotInfo*,
                                                         ContainerValidationSlotData const&);
    alignas(ContainerValidationSlotInfo) std::byte storage[sizeof(ContainerValidationSlotInfo)];
    auto const                                     resolve = reinterpret_cast<ResolveSlot>(sSlotInfoTarget);
    auto const release = [](ContainerValidationSlotInfo* info) { std::destroy_at(info); };
    std::unique_ptr<ContainerValidationSlotInfo, decltype(release)> info(
        resolve(validation, reinterpret_cast<ContainerValidationSlotInfo*>(storage), data),
        release
    );
    return getSlotStack(*info);
#else
    return getSlotStack(validation._createContainerValidatorSlotInfo(data));
#endif
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerScreenValidationTrySwapHook,
    ll::memory::HookPriority::Normal,
    ContainerScreenValidation,
    &ContainerScreenValidation::trySwap,
    ContainerValidationResult,
    ::ContainerValidationSlotData const& srcSlotData,
    ::ContainerValidationSlotData const& dstSlotData
) {
    if (!sEnabled) return origin(srcSlotData, dstSlotData);

    auto targetItem = getTransferStack(*this, srcSlotData);
    if (targetItem.isNull()) targetItem = getTransferStack(*this, dstSlotData);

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
    if (!sEnabled) return origin(slotInfo, stack, isWholeStackTransfer, isCheckOnly, forceIgnoreCapacity);

    ActiveItemStackGuard const guard(!stack.isNull() ? &stack : nullptr);
    return origin(slotInfo, stack, isWholeStackTransfer, isCheckOnly, forceIgnoreCapacity);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ContainerScreenValidationTryTransferHook,
    ll::memory::HookPriority::Normal,
    ContainerScreenValidation,
    &ContainerScreenValidation::tryTransfer,
    ContainerValidationResult,
    ::ContainerValidationSlotData const& srcSlotData,
    ::ContainerValidationSlotData const& dstSlotData,
    int                                  transferAmount,
    bool                                 isAllowingPartialTransfer
) {
    if (!sEnabled) return origin(srcSlotData, dstSlotData, transferAmount, isAllowingPartialTransfer);

    auto targetItem = getTransferStack(*this, srcSlotData);
    if (targetItem.isNull()) targetItem = getTransferStack(*this, dstSlotData);

    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(srcSlotData, dstSlotData, transferAmount, isAllowingPartialTransfer);
}

// The native member function returns this structure through caller-owned RDX storage.
LL_STATIC_HOOK(
    ContainerScreenValidationTryTransferSpecialHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSpecialTransferTarget),
    ContainerValidationResult*,
    ContainerScreenValidation&           validation,
    ContainerValidationResult*           result,
    ::ContainerValidationSlotData const& srcSlotData,
    int                                  transferAmount,
    ::ContainerScreenRequestActionType   actionType
) {
    if (!sEnabled) return origin(validation, result, srcSlotData, transferAmount, actionType);

    auto const                 targetItem = getTransferStack(validation, srcSlotData);
    ActiveItemStackGuard const guard(!targetItem.isNull() ? &targetItem : nullptr);
    return origin(validation, result, srcSlotData, transferAmount, actionType);
}

using ll::memory_literals::operator""_sig;

// TODO: Request MCAPI for ContainerScreenValidation::_tryTransferSpecial.
static constexpr std::array TransferContextHooks{
    SignatureHook::bind<ContainerScreenValidationTryTransferSpecialHook>(
        "ContainerScreenValidation::_tryTransferSpecial",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 38 01 00 00 48 8D AC 24 80 00 00 00 0F 29 B5 A0 00 00 00 48 C7 85 98 00 00 00 FE FF FF FF 48 89 D6 44 0F B6 AD 20 01 00 00"_sig,
        sSpecialTransferTarget
    ),
};

ll::Expected<> registerTransferContextHooks() {
    if (sEnabled) return {};
#ifdef LL_PLAT_C
    // TODO: Request MCAPI for ContainerScreenValidation::_createContainerValidatorSlotInfo on the client.
    sSlotInfoTarget =
        "55 41 57 41 56 56 57 53 48 83 EC 48 48 8D 6C 24 40 48 C7 45 00 FE FF FF FF 4C 89 C7 48 89 D6 48 89 CB 41 0F B6 00"_sig
            .resolve();
    if (!sSlotInfoTarget) return ll::makeStringError("ContainerScreenValidation slot resolver not found");
#endif
    if (auto result = installSignatureHooks(TransferContextHooks); !result) {
#ifdef LL_PLAT_C
        sSlotInfoTarget = nullptr;
#endif
        return result;
    }

    sEnabled = true;
    return {};
}

void unregisterTransferContextHooks() {
    sEnabled = false;
#ifdef LL_PLAT_C
    sSlotInfoTarget = nullptr;
#endif
    if (!removeSignatureHooks(TransferContextHooks)) {
        Main::getInstance().getSelf().getLogger().warn("Could not remove transfer context hooks");
    }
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
    if (!sEnabled) return origin(requestAction, isSrcHintSlot, isDstHintSlot, isSwap);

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
