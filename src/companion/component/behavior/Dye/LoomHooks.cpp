#include "companion/component/behavior/Dye/DyeBehavior.h"
#include "companion/component/behavior/Dye/DyeRuntime.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/inventory/simulation/validation/LoomDyeContainerValidation.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    LoomDyeItemAllowedHook,
    ll::memory::HookPriority::Normal,
    LoomDyeContainerValidation,
    &LoomDyeContainerValidation::$isItemAllowedInSlot,
    bool,
    ContainerScreenContext const& context,
    int                           slot,
    ItemStackBase const&          item,
    int                           amount,
    bool                          strict
) {
    // Native validation only checks Item::isDye; quantity/slot checks belong to
    // ContainerScreenValidation and must not be bypassed by this predicate.
    if (isDyeRuntimeEnabled()) return isStackDye(&item);
    return origin(context, slot, item, amount, strict);
}

} // namespace companion
