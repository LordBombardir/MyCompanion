#include "companion/component/behavior/Equippable/EquippableBehavior.h"
#include "companion/component/behavior/UseCooldown/UseCooldownBehavior.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/HandSlot.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>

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

    UseCooldownBehavior const cooldown(item);

    auto& result = origin(item, player, handSlot);

    cooldown.start(player);
    return result;
}

} // namespace companion
