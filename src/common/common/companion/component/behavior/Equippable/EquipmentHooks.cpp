#include "companion/component/behavior/Equippable/EquipmentAccess.h"
#include "companion/component/behavior/Equippable/EquippableBehavior.h"
#include "companion/component/behavior/Equippable/SlotUtils.h"
#include "companion/component/types/EquippableComponent.h"

#include <mc/world/level/Level.h>

#include <ll/api/memory/Hook.h>

#include <mc/deps/shared_types/legacy/actor/ArmorSlot.h>
#include <mc/world/Container.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/Mob.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/gamemode/InteractionResult.h>
#include <mc/world/item/DispensableItemUtils.h>
#include <mc/world/item/HandSlot.h>
#include <mc/world/item/HumanoidArmorItem.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/VanillaItemNames.h>
#include <mc/world/item/enchanting/Enchant.h>
#include <mc/world/item/enchanting/EnchantUtils.h>
#include <mc/world/level/BlockPos.h>
#include <mc/world/level/BlockSource.h>
#include <mc/world/level/GameType.h>
#include <mc/world/level/block/DispenserBlock.h>

#include <cmath>

namespace companion {

static bool dispenseEquipment(
    Equippable const& equipment,
    BlockSource&      region,
    Container&        container,
    int               slot,
    Vec3 const&       position
) {
    BlockPos const target(
        static_cast<int>(std::floor(position.x)),
        static_cast<int>(std::floor(position.y)),
        static_cast<int>(std::floor(position.z))
    );

    auto const predicate = [&](Mob const& mob) {
        return DispensableItemUtils::canDispenseToHumanoids(mob) && equipment.canBeEquippedBy(mob);
    };

    return DispensableItemUtils::tryDispenseEquipment(
        region,
        container,
        slot,
        target,
        equipment.slot,
        predicate,
        false
    );
}

// ============================================================================
// Dispenser equipping & dispensable / allowed_entities fields
// ============================================================================

LL_AUTO_TYPE_STATIC_HOOK(
    DispenserBlockEjectItemHook,
    ll::memory::HookPriority::Normal,
    DispenserBlock,
    &DispenserBlock::ejectItem,
    void,
    BlockSource&     region,
    Vec3 const&      pos,
    uchar            face,
    ItemStack const& item,
    Container&       container,
    int              slot,
    int              countLimit
) {
    if (auto const eq = EquippableComponent::get(item)) {
        if (eq->dispensable && dispenseEquipment(*eq, region, container, slot, pos)) return;
    }

    origin(region, pos, face, item, container, slot, countLimit);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    HumanoidArmorItemDispenseHook,
    ll::memory::HookPriority::Normal,
    HumanoidArmorItem,
    &HumanoidArmorItem::$dispense,
    bool,
    BlockSource& region,
    Container&   container,
    int          slot,
    Vec3 const&  pos,
    uchar        face
) {
    ItemStack const& item = container.getItem(slot);
    if (auto const eq = EquippableComponent::get(item)) {
        if (!eq->dispensable) {
            return false;
        }

        if (eq->allowedEntities.has_value()) {
            return dispenseEquipment(*eq, region, container, slot, pos);
        }
    }

    return origin(region, container, slot, pos, face);
}

// ============================================================================
// swappable field & equip_sound & allowed_entities
// ============================================================================

LL_AUTO_TYPE_INSTANCE_HOOK(
    HumanoidArmorItemUseHook,
    ll::memory::HookPriority::Normal,
    HumanoidArmorItem,
    &HumanoidArmorItem::$use,
    ItemStack&,
    ItemStack& item,
    Player&    player,
    HandSlot   handSlot
) {
    if (auto const eq = EquippableComponent::get(item)) {
        if (!eq->swappable || !eq->canBeEquippedBy(player)) {
            return item;
        }
    }

    return origin(item, player, handSlot);
}

} // namespace companion
