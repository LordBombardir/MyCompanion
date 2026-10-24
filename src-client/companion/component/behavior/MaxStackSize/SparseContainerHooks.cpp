#include "companion/component/types/MaxStackSizeComponent.h"

#include <algorithm>
#include <ll/api/memory/Hook.h>
#include <mc/world/containers/ContainerEnumName.h>
#include <mc/world/inventory/network/ContainerScreenContext.h>
#include <mc/world/inventory/network/SparseContainer.h>
#include <mc/world/item/ItemStack.h>

namespace companion {
LL_AUTO_TYPE_INSTANCE_HOOK(
    SparseContainerGetAvailableAddCountHook,
    ll::memory::HookPriority::Normal,
    SparseContainer,
    &SparseContainer::_getAvailableAddCount,
    int,
    ::ContainerScreenContext const& context,
    ::ContainerEnumName             name,
    ::ItemStack const&              itemInSlot
) {
    if (auto const size = MaxStackSizeComponent::get(itemInSlot)) {
        int const maxStack = std::clamp(*size, 1, 99);
        return std::max(0, maxStack - static_cast<int>(itemInSlot.mCount));
    }

    return origin(context, name, itemInSlot);
}
} // namespace companion
