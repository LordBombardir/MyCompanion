#include "companion/component/types/RepairCostComponent.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseGetBaseRepairCostHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::getBaseRepairCost,
    int
) {
    if (auto const cost = RepairCostComponent::get(*this)) {
        return *cost;
    }

    return origin();
}

} // namespace companion
