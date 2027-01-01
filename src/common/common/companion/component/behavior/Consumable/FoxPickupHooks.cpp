#include "companion/component/behavior/Consumable/ConsumableFoxBehavior.h"
#include "companion/component/behavior/Consumable/ConsumablePickupContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/entity/components_json_legacy/ShareableComponent.h>
#include <mc/world/actor/Mob.h>
#include <mc/world/actor/ai/goal/PickupItemsGoal.h>
#include <mc/world/actor/item/ItemActor.h>
#include <mc/world/item/ItemStack.h>

#include <atomic>

namespace companion {

static std::atomic_bool sEnabled{false};

template <class Call>
static decltype(auto) withPickupContext(Actor const& actor, Call&& native) {
    if (!sEnabled) return native();

    ConsumablePickupContext const context(actor);
    return native();
}

// Win64 member return ABI: the caller owns descriptor storage in RDX.
LL_AUTO_STATIC_HOOK(
    FoxPickupStackDescriptorHook,
    ll::memory::HookPriority::Normal,
    ll::memory::SymbolView{"?getDescriptor@ItemStackBase@@QEBA?AVItemDescriptor@@XZ"},
    ItemDescriptor*,
    ItemStackBase const& stack,
    ItemDescriptor*      storage
) {
    bool const customFood = ConsumablePickupContext::isCustomFood(stack);
    auto*      descriptor = origin(stack, storage);

    ConsumablePickupContext::record(*descriptor, customFood);
    return descriptor;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoxPickupDescriptorMatchHook,
    ll::memory::HookPriority::Normal,
    ItemDescriptor,
    static_cast<bool (ItemDescriptor::*)(ItemDescriptor const&, bool) const>(&ItemDescriptor::sameItem),
    bool,
    ItemDescriptor const& candidate,
    bool                  compareAux
) {
    bool const customFood = ConsumablePickupContext::matchesFood(*this, candidate);
    return origin(candidate, compareAux) || customFood;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoxPickupShareableRuleHook,
    ll::memory::HookPriority::Normal,
    PickupItemsGoal,
    &PickupItemsGoal::_getShareableItem,
    SharedTypes::v1_26_60::ShareableComponentDefinition::ShareableData const*,
    ItemStack const& item
) {
    return withPickupContext(mMob, [&] { return origin(item); });
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoxPickupPermissionHook,
    ll::memory::HookPriority::Normal,
    ShareableComponent,
    &ShareableComponent::willPickup,
    bool,
    Actor const&     owner,
    ItemStack const& item,
    bool             canPickupAnyItem,
    bool             canPickupToHandOrEquipment
) {
    return withPickupContext(owner, [&] { return origin(owner, item, canPickupAnyItem, canPickupToHandOrEquipment); });
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoxPickupCountHook,
    ll::memory::HookPriority::Normal,
    ShareableComponent,
    &ShareableComponent::getCountToPickUp,
    int,
    Actor const&     owner,
    ItemStack const& item
) {
    return withPickupContext(owner, [&] { return origin(owner, item); });
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoxPickupSlotHook,
    ll::memory::HookPriority::Normal,
    ShareableComponent,
    &ShareableComponent::getSlotToSwap,
    int,
    Actor const&     owner,
    ItemActor const& item
) {
    return withPickupContext(owner, [&] { return origin(owner, item); });
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoxPickupInventoryHook,
    ll::memory::HookPriority::Normal,
    ShareableComponent,
    &ShareableComponent::itemBelongsInInventory,
    bool,
    Actor const&     owner,
    ItemStack const& item,
    bool             canPickupToHandOrEquipment
) {
    return withPickupContext(owner, [&] { return origin(owner, item, canPickupToHandOrEquipment); });
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoxPickupWantHook,
    ll::memory::HookPriority::Normal,
    ShareableComponent,
    &ShareableComponent::wantsMore,
    int,
    Actor const&     owner,
    ItemStack const& item
) {
    return withPickupContext(owner, [&] { return origin(owner, item); });
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoxPickupSurplusHook,
    ll::memory::HookPriority::Normal,
    ShareableComponent,
    &ShareableComponent::hasSurplus,
    int,
    Actor const&     owner,
    ItemStack const& item,
    ItemStack&       result,
    bool             includeStackSize
) {
    return withPickupContext(owner, [&] { return origin(owner, item, result, includeStackSize); });
}

ll::Expected<> registerFoxPickupHooks() {
    sEnabled = true;
    return {};
}

void unregisterFoxPickupHooks() { sEnabled = false; }

} // namespace companion
