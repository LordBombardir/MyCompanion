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

void*            sSetCountTarget        = nullptr;
void*            sAddCountTarget        = nullptr;
void*            sDynamicAddCountTarget = nullptr;
std::atomic_bool sEnabled{false};

std::optional<int> customAddCount(ItemStackBase const& item) {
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

} // namespace

LL_STATIC_HOOK(
    ContainerValidationBaseGetAvailableSetCountHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSetCountTarget),
    int,
    ContainerValidationBase const& validation,
    int const                      slot,
    ::ItemStackBase const&         item
) {
    if (!sEnabled) return origin(validation, slot, item);
    if (auto const size = MaxStackSizeComponent::get(item)) {
        return std::clamp(*size, 1, 99);
    }
    if (gActiveItemStack) {
        if (auto const size = MaxStackSizeComponent::get(*gActiveItemStack)) {
            return std::clamp(*size, 1, 99);
        }
    }

    return origin(validation, slot, item);
}

LL_STATIC_HOOK(
    ContainerValidationBaseGetAllowedAddCountHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sAddCountTarget),
    int,
    ContainerValidationBase const&  validation,
    ::ContainerScreenContext const& screenContext,
    ::ItemStackBase const&          itemInSlot
) {
    if (auto const count = sEnabled ? customAddCount(itemInSlot) : std::nullopt) return *count;
    return origin(validation, screenContext, itemInSlot);
}

LL_STATIC_HOOK(
    DynamicContainerValidationGetAllowedAddCountHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sDynamicAddCountTarget),
    int,
    DynamicContainerValidation const& validation,
    ::ContainerScreenContext const&   screenContext,
    ::ItemStackBase const&            itemInSlot
) {
    if (auto const count = sEnabled ? customAddCount(itemInSlot) : std::nullopt) return *count;
    return origin(validation, screenContext, itemInSlot);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for the container set/add count validators.
constexpr std::array kHooks{
    SignatureHook::bind<ContainerValidationBaseGetAvailableSetCountHook>(
        "ContainerValidationBase::getAvailableSetCount",
        "55 56 57 53 48 83 EC 38 48 8D 6C 24 30 48 C7 45 00 FE FF FF FF 4C 89 C6 49 8B 00 48 8B 40 28"_sig,
        sSetCountTarget
    ),
    SignatureHook::bind<ContainerValidationBaseGetAllowedAddCountHook>(
        "ContainerValidationBase::getAllowedAddCount",
        "55 56 57 53 48 83 EC 38 48 8D 6C 24 30 48 C7 45 00 FE FF FF FF 4C 89 C6 49 8B 48 08"_sig,
        sAddCountTarget
    ),
    SignatureHook::bind<DynamicContainerValidationGetAllowedAddCountHook>(
        "DynamicContainerValidation::getAllowedAddCount",
        "55 41 57 41 56 56 57 53 48 83 EC 58 48 8D 6C 24 50 48 C7 45 00 FE FF FF FF 4C 89 C6 48 89 D3"_sig,
        sDynamicAddCountTarget
    ),
};
} // namespace

ll::Expected<> registerMaxStackValidationHooks() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterMaxStackValidationHooks() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
