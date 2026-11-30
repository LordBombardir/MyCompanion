#include "companion/component/behavior/Dye/DyeBehavior.h"
#include "companion/component/behavior/Dye/DyeRuntime.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/inventory/simulation/validation/LoomDyeContainerValidation.h>

#include <array>

namespace companion {
namespace {
void* sValidationTarget = nullptr;
}

LL_STATIC_HOOK(
    LoomDyeItemAllowedHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sValidationTarget),
    bool,
    LoomDyeContainerValidation const& validation,
    ContainerScreenContext const&     context,
    int                               slot,
    ItemStackBase const&              item,
    int                               amount,
    bool                              strict
) {
    // Native validation only checks Item::isDye; quantity/slot checks belong to
    // ContainerScreenValidation and must not be bypassed by this predicate.
    if (isDyeRuntimeEnabled()) return isStackDye(&item);
    return origin(validation, context, slot, item, amount, strict);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for LoomDyeContainerValidation::isItemAllowedInSlot.
constexpr std::array kHooks{SignatureHook::bind<LoomDyeItemAllowedHook>(
    "LoomDyeContainerValidation::isItemAllowedInSlot",
    "49 8B 41 08 48 85 C0 74 ?? 48 8B 08 48 85 C9 74 ?? 48 8B 01 48 8B 80 80 00 00 00 48 8B 15 ?? ?? ?? ??"_sig,
    sValidationTarget
)};
} // namespace

ll::Expected<> registerLoomDyeHook() { return installSignatureHooks(kHooks); }
void           unregisterLoomDyeHook() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
