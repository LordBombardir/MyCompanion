#include "mod/component/types/EquippableComponent.h"
#include "mod/hook/util/SlotUtils.h"

#include <ll/api/memory/Hook.h>

#include <mc/deps/shared_types/legacy/LevelSoundEvent.h>
#include <mc/deps/shared_types/legacy/actor/ArmorSlot.h>
#include <mc/world/Container.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/gamemode/InteractionResult.h>
#include <mc/world/item/DispensableItemUtils.h>
#include <mc/world/item/HandSlot.h>
#include <mc/world/item/HumanoidArmorItem.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/VanillaItemNames.h>
#include <mc/world/item/enchanting/Enchant.h>
#include <mc/world/item/enchanting/EnchantUtils.h>
#include <mc/world/level/BlockPos.h>
#include <mc/world/level/BlockSource.h>
#include <mc/world/level/GameType.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/block/DispenserBlock.h>

#include <cmath>

namespace companion {

// ============================================================================
// Dispenser equipping & dispensable field
// ============================================================================

using DispenserEjectItemFn = void (*)(
    BlockSource&     region,
    Vec3 const&      pos,
    uchar            face,
    ItemStack const& item,
    Container&       container,
    int              slot,
    int              countLimit
);

LL_AUTO_TYPE_STATIC_HOOK(
    DispenserBlockEjectItemHook,
    ll::memory::HookPriority::Normal,
    DispenserBlock,
    static_cast<DispenserEjectItemFn>(&DispenserBlock::ejectItem),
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
        if (eq->dispensable) {
            BlockPos const targetPos(
                static_cast<int>(std::floor(pos.x)),
                static_cast<int>(std::floor(pos.y)),
                static_cast<int>(std::floor(pos.z))
            );
            if (DispensableItemUtils::tryDispenseEquipment(
                    region,
                    container,
                    slot,
                    targetPos,
                    eq->slot,
                    DispensableItemUtils::canDispenseToHumanoids,
                    false
                )) {
                return;
            }
        }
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
    }

    return origin(region, container, slot, pos, face);
}

// ============================================================================
// swappable field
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
        if (!eq->swappable) {
            return item;
        }
    }

    return origin(item, player, handSlot);
}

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
    if (auto const eq = EquippableComponent::get(item)) {
        if (eq->swappable) {
            if (auto const armorSlot = toArmorSlot(eq->slot)) {
                ItemStack const currentArmor = player.getArmor(*armorSlot);

                if (!currentArmor.isNull() && currentArmor.mCount > 0) {
                    if (currentArmor.mItem.get() == item.mItem.get() && currentArmor.matchesItem(item)) {
                        return item;
                    }
                }

                bool const hasBinding = !currentArmor.isNull() && currentArmor.mCount > 0
                                     && EnchantUtils::hasEnchant(Enchant::Type::CurseOfBinding, currentArmor);

                if (!hasBinding || player.getPlayerGameType() == GameType::Creative) {
                    if (item.mCount <= 1) {
                        ItemStack swappedToHand = currentArmor.isNull() ? ItemStack::EMPTY_ITEM() : currentArmor;
                        ItemStack toEquip       = item;

                        toEquip.mCount = 1;
                        player.setArmor(*armorSlot, toEquip);
                        item = swappedToHand;
                    } else {
                        ItemStack toEquip = item.clone();

                        toEquip.mCount = 1;
                        if (player.getPlayerGameType() != GameType::Creative) {
                            item.remove(1);
                        }

                        player.setArmor(*armorSlot, toEquip);
                        if (!currentArmor.isNull() && currentArmor.mCount > 0) {
                            ItemStack copy = currentArmor;
                            if (!player.add(copy)) {
                                if (!player.getLevel().isClientSide()) {
                                    player.drop(copy, false);
                                }
                            }
                        }
                    }

                    player.playPredictiveSynchronizedSound(
                        SharedTypes::Legacy::LevelSoundEvent::EquipGeneric,
                        player.getPosition(),
                        -1,
                        false
                    );
                    return item;
                }
            }
        }
    }

    return origin(item, player, handSlot);
}

// ============================================================================
// equip_on_interact & can_be_sheared fields
// ============================================================================

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerInteractHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::interact,
    InteractionResult,
    Actor&      actor,
    Vec3 const& location
) {
    if (actor.isPlayer() || !actor.isAlive()) {
        return origin(actor, location);
    }

    ItemStack const& inHand = getSelectedItem();

    // 1. can_be_sheared: If player holds shears and target is wearing a shearable item
    if (!inHand.isNull() && inHand.mItem && inHand.isInstance(VanillaItemNames::Shears(), false)) {
        for (int i = 0; i < 5; ++i) {
            auto const armorSlot = static_cast<SharedTypes::Legacy::ArmorSlot>(i);

            ItemStack const& armor = actor.getArmor(armorSlot);
            if (!armor.isNull() && armor.mCount > 0) {
                if (auto const eq = EquippableComponent::get(armor)) {
                    if (eq->canBeSheared) {
                        bool const hasBinding = EnchantUtils::hasEnchant(Enchant::Type::CurseOfBinding, armor);
                        if (!hasBinding || getPlayerGameType() == GameType::Creative) {
                            if (getPlayerGameType() != GameType::Creative) {
                                ItemStack shearsCopy = inHand;
                                shearsCopy.hurtAndBreak(1, this);
                                setSelectedItem(shearsCopy);
                            }

                            playPredictiveSynchronizedSound(
                                SharedTypes::Legacy::LevelSoundEvent::Shear,
                                actor.getPosition(),
                                -1,
                                false
                            );

                            ItemStack dropped = armor;
                            actor.setArmor(armorSlot, ItemStack::EMPTY_ITEM());

                            if (!getLevel().isClientSide()) {
                                actor.drop(dropped, false);
                            }

                            InteractionResult result{};
                            result.mSuccess = true;
                            result.mSwing   = true;
                            return result;
                        }
                    }
                }
            }
        }
    }

    // 2. equip_on_interact: If player holds an item with equip_on_interact == true
    if (!inHand.isNull() && inHand.mCount > 0) {
        if (auto const eq = EquippableComponent::get(inHand)) {
            if (eq->equipOnInteract) {
                if (auto const armorSlot = toArmorSlot(eq->slot)) {
                    ItemStack const& currentArmor = actor.getArmor(*armorSlot);
                    if (currentArmor.isNull() || currentArmor.mCount == 0) {
                        ItemStack toEquip = inHand.clone();

                        toEquip.mCount = 1;
                        actor.setArmor(*armorSlot, toEquip);

                        if (getPlayerGameType() != GameType::Creative) {
                            ItemStack handCopy = inHand;
                            handCopy.remove(1);

                            setSelectedItem(handCopy);
                        }

                        playPredictiveSynchronizedSound(
                            SharedTypes::Legacy::LevelSoundEvent::EquipGeneric,
                            actor.getPosition(),
                            -1,
                            false
                        );

                        InteractionResult result{};
                        result.mSuccess = true;
                        result.mSwing   = true;
                        return result;
                    }
                }
            }
        }
    }

    return origin(actor, location);
}

} // namespace companion
