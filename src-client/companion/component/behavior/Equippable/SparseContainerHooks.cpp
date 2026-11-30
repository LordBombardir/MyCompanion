#include "companion/component/behavior/Equippable/EquipmentValidation.h"
#include "companion/component/behavior/Equippable/EquippableBehavior.h"
#include "companion/integration/inventory/ContainerTransferHooks.h"
#include "companion/runtime/SignatureHooks.h"

#include <algorithm>
#include <array>

#include <ll/api/memory/Hook.h>
#include <mc/world/containers/ContainerEnumName.h>
#include <mc/world/containers/FullContainerName.h>
#include <mc/world/containers/controllers/ItemAddType.h>
#include <mc/world/containers/controllers/ItemSetType.h>
#include <mc/world/inventory/network/ContainerScreenContext.h>
#include <mc/world/inventory/network/SparseContainer.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

namespace {

void* sCanSetTarget = nullptr;
void* sCanAddTarget = nullptr;

class SlotCallbackGuard final {
    using Callback = std::function<bool(int, ItemStackBase const&, int)>;

    Callback* mCallback;
    Callback  mOriginal;

public:
    explicit SlotCallbackGuard(Callback* callback) : mCallback(callback) {
        if (mCallback) {
            mOriginal.swap(*mCallback);
        }
    }

    ~SlotCallbackGuard() {
        if (mCallback) {
            mOriginal.swap(*mCallback);
        }
    }

    SlotCallbackGuard(SlotCallbackGuard const&)            = delete;
    SlotCallbackGuard& operator=(SlotCallbackGuard const&) = delete;
};

bool isEquipmentContainer(ContainerEnumName name) {
    return name == ContainerEnumName::ArmorContainer || name == ContainerEnumName::OffhandContainer
        || name == ContainerEnumName::HorseEquipContainer;
}

} // namespace

LL_STATIC_HOOK(
    SparseContainerCanSetHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sCanSetTarget),
    ItemSetType,
    SparseContainer&              container,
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
    auto& callbacks = container.mItemAllowedInSlotCallbacks.get();
    // The game's enum hasher differs from the STL used by the mod; do not use find() on its buckets.
    auto callback =
        std::find_if(callbacks.begin(), callbacks.end(), [&](auto const& entry) { return entry.first == name.mName; });

    SlotCallbackGuard guard(allowed && *allowed && callback != callbacks.end() ? &callback->second : nullptr);
    return origin(container, context, name, slot, item, amount);
}

LL_STATIC_HOOK(
    SparseContainerCanAddHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sCanAddTarget),
    ItemAddType,
    SparseContainer const&        container,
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

    return origin(container, context, openContainerNetId, slot, item, amount);
}

namespace {
using namespace ll::memory_literals;
// TODO: Request MCAPI for SparseContainer::canSet and canAdd.
constexpr std::array kHooks{
    SignatureHook::bind<SparseContainerCanSetHook>(
        "SparseContainer::canSet",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 83 EC 58 48 8D 6C 24 50 48 C7 45 00 FE FF FF FF 44 8B 6D 78"_sig,
        sCanSetTarget
    ),
    SignatureHook::bind<SparseContainerCanAddHook>(
        "SparseContainer::canAdd",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 83 EC 38 48 8D 6C 24 30 48 C7 45 00 FE FF FF FF BE 02 00 00 00"_sig,
        sCanAddTarget
    ),
};
} // namespace

ll::Expected<> registerSparseEquipmentHooks() { return installSignatureHooks(kHooks); }

void unregisterSparseEquipmentHooks() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
