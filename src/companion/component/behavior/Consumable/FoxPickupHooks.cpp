#include "companion/component/behavior/Consumable/ConsumablePickupContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/entity/components_json_legacy/ShareableComponent.h>
#include <mc/world/actor/Mob.h>
#include <mc/world/actor/ai/goal/PickupItemsGoal.h>
#include <mc/world/actor/item/ItemActor.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    FoxPickupStackDescriptorHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::getDescriptor,
    ItemDescriptor
) {
    bool const customFood = ConsumablePickupContext::isCustomFood(*this);

    auto result = origin();

    ConsumablePickupContext::record(result, customFood);
    return result;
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
    Shareable const*,
    ItemStack const& item
) {
    ConsumablePickupContext const context(mMob);
    return origin(item);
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
    ConsumablePickupContext const context(owner);
    return origin(owner, item, canPickupAnyItem, canPickupToHandOrEquipment);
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
    ConsumablePickupContext const context(owner);
    return origin(owner, item);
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
    ConsumablePickupContext const context(owner);
    return origin(owner, item);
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
    ConsumablePickupContext const context(owner);
    return origin(owner, item, canPickupToHandOrEquipment);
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
    ConsumablePickupContext const context(owner);
    return origin(owner, item);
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
    ConsumablePickupContext const context(owner);
    return origin(owner, item, result, includeStackSize);
}

} // namespace companion
