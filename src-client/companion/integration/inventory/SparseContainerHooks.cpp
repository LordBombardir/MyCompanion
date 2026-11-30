#include "companion/integration/inventory/ContainerTransferHooks.h"

#include "companion/component/behavior/Equippable/EquippableBehavior.h"
#include "companion/component/behavior/MaxStackSize/StackCapacity.h"
#include "companion/runtime/SignatureHooks.h"

#include <array>
#include <ll/api/memory/Hook.h>
#include <mc/world/containers/ContainerEnumName.h>
#include <mc/world/containers/FullContainerName.h>
#include <mc/world/inventory/network/ContainerScreenContext.h>
#include <mc/world/inventory/network/SparseContainer.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

namespace {
void* sCapacityTarget = nullptr;

bool isEquipmentContainer(ContainerEnumName name) {
    return name == ContainerEnumName::ArmorContainer || name == ContainerEnumName::OffhandContainer
        || name == ContainerEnumName::HorseEquipContainer;
}
} // namespace


LL_STATIC_HOOK(
    SparseContainerGetAvailableSetCountHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sCapacityTarget),
    int,
    SparseContainer const&        container,
    ContainerScreenContext const& context,
    FullContainerName const&      name,
    int                           slot,
    ItemStackBase const&          item
) {
    if (isEquipmentContainer(name.mName)) {
        if (!EquippableBehavior::allowsContainerItem(name.mName, item, context.mPlayer)) {
            return 0;
        }

        return origin(container, context, name, slot, item);
    }

    if (auto const size = StackCapacity::getLimit(item)) {
        return *size;
    }

    return origin(container, context, name, slot, item);
}

namespace {
using namespace ll::memory_literals;
// TODO: Request MCAPI for SparseContainer::getAvailableSetCount.
constexpr std::array kHooks{SignatureHook::bind<SparseContainerGetAvailableSetCountHook>(
    "SparseContainer::getAvailableSetCount",
    "55 41 57 41 56 56 57 53 48 83 EC 48 48 8D 6C 24 40 48 C7 45 00 FE FF FF FF 44 89 CF 4D 89 C7 49 89 D6"_sig,
    sCapacityTarget
)};
} // namespace

ll::Expected<> registerSparseCapacityHook() { return installSignatureHooks(kHooks); }

void unregisterSparseCapacityHook() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
