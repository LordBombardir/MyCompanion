#include "companion/integration/inventory/ContainerTransferHooks.h"

#include "companion/component/behavior/Equippable/EquippableBehavior.h"
#include "companion/component/behavior/MaxStackSize/StackCapacity.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/containers/ContainerEnumName.h>
#include <mc/world/containers/FullContainerName.h>
#include <mc/world/inventory/network/ContainerScreenContext.h>
#include <mc/world/inventory/network/SparseContainer.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

static bool isEquipmentContainer(ContainerEnumName name) {
    return name == ContainerEnumName::ArmorContainer || name == ContainerEnumName::OffhandContainer
        || name == ContainerEnumName::HorseEquipContainer;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    SparseContainerGetAvailableSetCountHook,
    ll::memory::HookPriority::Normal,
    SparseContainer,
    &SparseContainer::getAvailableSetCount,
    int,
    ContainerScreenContext const& context,
    FullContainerName const&      name,
    int                           slot,
    ItemStackBase const&          item
) {
    if (isEquipmentContainer(name.mName)) {
        if (!EquippableBehavior::allowsContainerItem(name.mName, item, context.mPlayer)) {
            return 0;
        }

        return origin(context, name, slot, item);
    }

    if (auto const size = StackCapacity::getLimit(item)) {
        return *size;
    }

    return origin(context, name, slot, item);
}

} // namespace companion
