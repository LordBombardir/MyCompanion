#include "companion/component/behavior/MaxStackSize/MaxStackSizeRuntime.h"
#include "companion/component/types/MaxStackSizeComponent.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <algorithm>
#include <ll/api/memory/Hook.h>
#include <mc/world/item/ItemGroup.h>
#include <mc/world/item/ItemInstance.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemGroupCtorHook,
    ll::memory::HookPriority::Normal,
    ItemGroup,
    static_cast<void* (ItemGroup::*)(ItemInstance const&, int)>(&ItemGroup::$ctor),
    void*,
    ItemInstance const& item,
    int                 count
) {
    ActiveItemStackGuard const guard(&item);

    auto* result = origin(item, count);
    if (auto const size = MaxStackSizeComponent::get(item)) {
        mStackSize = std::clamp(count, 0, std::clamp(*size, 1, 99));
    }

    return result;
}

} // namespace companion
