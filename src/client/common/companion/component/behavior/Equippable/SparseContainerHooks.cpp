#include "companion/component/behavior/Equippable/EquipmentValidation.h"
#include "companion/component/behavior/Equippable/EquippableBehavior.h"
#include "companion/integration/inventory/ContainerTransferHooks.h"

#include <algorithm>

#include <ll/api/memory/Hook.h>
#include <mc/world/containers/ContainerEnumName.h>
#include <mc/world/containers/FullContainerName.h>
#include <mc/world/containers/controllers/ItemAddType.h>
#include <mc/world/containers/controllers/ItemSetType.h>
#include <mc/world/inventory/network/ContainerScreenContext.h>
#include <mc/world/inventory/network/SparseContainer.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

class EquippableSlotCallbackGuard final {
    using Callback = std::function<bool(int, ItemStackBase const&, int)>;

    Callback* mCallback;
    Callback  mOriginal;

public:
    explicit EquippableSlotCallbackGuard(Callback* callback) : mCallback(callback) {
        if (mCallback) {
            mOriginal.swap(*mCallback);
        }
    }

    ~EquippableSlotCallbackGuard() {
        if (mCallback) {
            mOriginal.swap(*mCallback);
        }
    }

    EquippableSlotCallbackGuard(EquippableSlotCallbackGuard const&)            = delete;
    EquippableSlotCallbackGuard& operator=(EquippableSlotCallbackGuard const&) = delete;
};

static bool isEquipmentContainer(ContainerEnumName name) {
    return name == ContainerEnumName::ArmorContainer || name == ContainerEnumName::OffhandContainer
        || name == ContainerEnumName::HorseEquipContainer;
}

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
    if (isEquipmentContainer(name.mName)) {
        if (!EquippableBehavior::allowsContainerItem(name.mName, item, context.mPlayer)) {
            return ItemSetType::None;
        }
    }

    auto const allowed = EquipmentValidation::allowsItem(context, name.mName, slot, item, amount);
    if (allowed && !*allowed) {
        return ItemSetType::None;
    }

    // Native delegates duplicate the item-type check instead of calling the virtual validator.
    // Replace only that check for this call; slot, capacity, stacking and removal checks stay native.
    auto& callbacks = mItemAllowedInSlotCallbacks.get();
    // The game's enum hasher differs from the STL used by the mod; do not use find() on its buckets.
    auto callback =
        std::find_if(callbacks.begin(), callbacks.end(), [&](auto const& entry) { return entry.first == name.mName; });

    EquippableSlotCallbackGuard guard(allowed && *allowed && callback != callbacks.end() ? &callback->second : nullptr);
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
    if (isEquipmentContainer(openContainerNetId.mName)) {
        if (!EquippableBehavior::allowsContainerItem(openContainerNetId.mName, item, context.mPlayer)) {
            return ItemAddType::None;
        }
    }

    if (auto allowed = EquipmentValidation::allowsItem(context, openContainerNetId.mName, slot, item, amount);
        allowed && !*allowed) {
        return ItemAddType::None;
    }

    return origin(context, openContainerNetId, slot, item, amount);
}

} // namespace companion
