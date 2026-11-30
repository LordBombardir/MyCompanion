#include "companion/component/ComponentStorage.h"
#include "companion/component/behavior/Consumable/ConsumableBehavior.h"
#include "companion/component/behavior/Equippable/EquippableBehavior.h"
#include "companion/component/behavior/KineticWeapon/KineticNativeUseSoundContext.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponBehavior.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponUseContext.h"
#include "companion/component/behavior/UseCooldown/UseCooldownBehavior.h"
#include "companion/component/types/ConsumableComponent.h"
#include "companion/component/types/KineticWeaponComponent.h"

#include <ll/api/memory/Hook.h>
#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/HandSlot.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/components/ComponentItem.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemUseHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$use,
    ItemStack&,
    ItemStack& item,
    Player&    player,
    HandSlot   handSlot
) {
    KineticWeaponUseContext const      kinetic(player, handSlot);
    KineticNativeUseSoundContext const nativeSound(player, item, handSlot);

    if (UseCooldownBehavior(item).isBlocked(player)) return item;

    ItemStack equipped;
    switch (EquippableBehavior::tryEquip(item, player, equipped)) {
    case EquipmentUseResult::Blocked:
        return item;
    case EquipmentUseResult::Equipped:
        UseCooldownBehavior(equipped).start(player);
        return item;
    case EquipmentUseResult::Unhandled:
        break;
    }

    std::optional<ItemStack> before;
    if (ComponentStorage::has(item, ConsumableComponent::kId)
        || ComponentStorage::has(item, KineticWeaponComponent::kId)) {
        before.emplace(item);
    }

    auto const owner = player.getEntityContext().getWeakRef();

    auto& result = origin(item, player, handSlot);
    auto  alive  = owner.tryUnwrap();

    if (!alive || &*alive != &player || alive->mRemoved) return result;
    if (before && !KineticWeaponBehavior::afterNativeUse(*before, result, player, handSlot)) {
        ConsumableBehavior::afterNativeUse(*before, result, player, handSlot);
    }

    return result;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentItemUseHook,
    ll::memory::HookPriority::Normal,
    ComponentItem,
    &ComponentItem::$use,
    ItemStack&,
    ItemStack& item,
    Player&    player,
    HandSlot   handSlot
) {
    KineticWeaponUseContext const      kinetic(player, handSlot);
    KineticNativeUseSoundContext const nativeSound(player, item, handSlot);

    if (UseCooldownBehavior(item).isBlocked(player)) return item;

    std::optional<ItemStack> before;
    if (ComponentStorage::has(item, ConsumableComponent::kId)
        || ComponentStorage::has(item, KineticWeaponComponent::kId)) {
        before.emplace(item);
    }

    auto const owner = player.getEntityContext().getWeakRef();

    auto& result = origin(item, player, handSlot);
    auto  alive  = owner.tryUnwrap();

    if (!alive || &*alive != &player || alive->mRemoved) return result;
    if (before && !KineticWeaponBehavior::afterNativeUse(*before, result, player, handSlot)) {
        ConsumableBehavior::afterNativeUse(*before, result, player, handSlot);
    }

    return result;
}

} // namespace companion
