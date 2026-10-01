#include "companion/component/types/EquippableComponent.h"

#include <ll/api/memory/Hook.h>

#include <mc/world/actor/player/Player.h>
#include <mc/world/containers/ContainerEnumName.h>
#include <mc/world/containers/FullContainerName.h>
#include <mc/world/containers/controllers/ItemAddType.h>
#include <mc/world/containers/controllers/ItemSetType.h>
#include <mc/world/inventory/network/ContainerScreenContext.h>
#include <mc/world/inventory/network/SparseContainer.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

// ============================================================================
// Direct inventory moving (cursor drop, shift-click auto-place, client validation)
// ============================================================================

LL_AUTO_TYPE_INSTANCE_HOOK(
    SparseContainerCanSetHook,
    ll::memory::HookPriority::Normal,
    SparseContainer,
    &SparseContainer::canSet,
    ItemSetType,
    ContainerScreenContext const& context,
    FullContainerName const&      name,
    int                           slot,
    ItemStackBase const&          item,
    int                           amount
) {
    if (name.mName == ContainerEnumName::ArmorContainer || name.mName == ContainerEnumName::OffhandContainer) {
        if (!item.isNull() && item.mCount > 0) {
            if (auto const eq = EquippableComponent::get(item)) {
                if (context.mPlayer && !eq->canBeEquippedBy(*context.mPlayer)) {
                    return ItemSetType::None;
                }
            }
        }
    }

    return origin(context, name, slot, item, amount);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    SparseContainerCanAddHook,
    ll::memory::HookPriority::Normal,
    SparseContainer,
    &SparseContainer::canAdd,
    ItemAddType,
    ContainerScreenContext const& context,
    FullContainerName const&      openContainerNetId,
    int                           slot,
    ItemStackBase const&          item,
    int                           amount
) {
    if (openContainerNetId.mName == ContainerEnumName::ArmorContainer
        || openContainerNetId.mName == ContainerEnumName::OffhandContainer) {
        if (!item.isNull() && item.mCount > 0) {
            if (auto const eq = EquippableComponent::get(item)) {
                if (context.mPlayer && !eq->canBeEquippedBy(*context.mPlayer)) {
                    return ItemAddType::None;
                }
            }
        }
    }

    return origin(context, openContainerNetId, slot, item, amount);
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
    if (name.mName == ContainerEnumName::ArmorContainer || name.mName == ContainerEnumName::OffhandContainer) {
        if (!item.isNull() && item.mCount > 0) {
            if (auto const eq = EquippableComponent::get(item)) {
                if (context.mPlayer && !eq->canBeEquippedBy(*context.mPlayer)) {
                    return 0;
                }
            }
        }
    }

    return origin(context, name, slot, item);
}

} // namespace companion
