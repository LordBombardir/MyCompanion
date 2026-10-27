#include "companion/component/behavior/Equippable/EquipmentAccess.h"
#include "companion/component/behavior/Equippable/EquippableBehavior.h"
#include "companion/component/behavior/Equippable/SlotUtils.h"
#include "companion/component/types/EquippableComponent.h"

#include <bitset>
#include <mc/world/actor/ActorDamageSource.h>
#include <mc/world/level/Level.h>

#include <ll/api/memory/Hook.h>

#include <mc/deps/shared_types/legacy/actor/ArmorSlot.h>
#include <mc/world/Container.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/ArmorStand.h>
#include <mc/world/actor/Mob.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/gamemode/InteractionResult.h>
#include <mc/world/inventory/network/ContainerScreenContext.h>
#include <mc/world/inventory/simulation/validation/ArmorContainerValidation.h>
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
        if (eq->dispensable) {
            BlockPos const targetPos(
                static_cast<int>(std::floor(pos.x)),
                static_cast<int>(std::floor(pos.y)),
                static_cast<int>(std::floor(pos.z))
            );
            auto const predicate = [&](Mob const& mob) -> bool {
                if (!DispensableItemUtils::canDispenseToHumanoids(mob)) {
                    return false;
                }
                return eq->canBeEquippedBy(mob);
            };

            if (DispensableItemUtils::tryDispenseEquipment(
                    region,
                    container,
                    slot,
                    targetPos,
                    eq->slot,
                    predicate,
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

        if (eq->allowedEntities.has_value()) {
            BlockPos const targetPos(
                static_cast<int>(std::floor(pos.x)),
                static_cast<int>(std::floor(pos.y)),
                static_cast<int>(std::floor(pos.z))
            );
            auto const predicate = [&](Mob const& mob) -> bool {
                if (!DispensableItemUtils::canDispenseToHumanoids(mob)) {
                    return false;
                }
                return eq->canBeEquippedBy(mob);
            };

            return DispensableItemUtils::tryDispenseEquipment(
                region,
                container,
                slot,
                targetPos,
                eq->slot,
                predicate,
                false
            );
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

// ============================================================================
// equip_on_interact, can_be_sheared & shearing_sound fields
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

                            EquippableBehavior::playSoundEvent(*this, eq->shearingSound, actor.getPosition());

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
            if (eq->equipOnInteract && eq->canBeEquippedBy(actor)) {
                if (auto const* current = EquipmentAccess::getItem(actor, eq->slot)) {
                    ItemStack const& currentEquipment = *current;
                    if (currentEquipment.isNull() || currentEquipment.mCount == 0) {
                        if (eq->slot == SharedTypes::Legacy::EquipmentSlot::Saddle && getLevel().isClientSide()) {
                            // Send the interaction to the server without executing entity events in prediction.
                            InteractionResult result{};
                            result.mSuccess = true;
                            result.mSwing   = true;
                            return result;
                        }

                        ItemStack toEquip = inHand.clone();

                        toEquip.mCount = 1;
                        if (!EquipmentAccess::setItem(actor, eq->slot, toEquip)) {
                            return origin(actor, location);
                        }

                        if (getPlayerGameType() != GameType::Creative) {
                            ItemStack handCopy = inHand;
                            handCopy.remove(1);

                            setSelectedItem(handCopy);
                        }

                        EquippableBehavior::playSoundEvent(*this, eq->equipSound, actor.getPosition());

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

// ============================================================================
// ArmorStand interaction & swapping allowed_entities enforcement
// ============================================================================

LL_AUTO_TYPE_INSTANCE_HOOK(
    ArmorStandTrySwapItemHook,
    ll::memory::HookPriority::Normal,
    ArmorStand,
    &ArmorStand::_trySwapItem,
    bool,
    Player&                            player,
    SharedTypes::Legacy::EquipmentSlot slot
) {
    ItemStack const& heldItem = player.getSelectedItem();
    if (!heldItem.isNull() && heldItem.mCount > 0) {
        if (auto const eq = EquippableComponent::get(heldItem)) {
            if (!eq->canBeEquippedBy(*this)) {
                return false;
            }
        }
    }
    return origin(player, slot);
}

// ============================================================================
// ArmorContainerValidation transaction validation
// ============================================================================

LL_AUTO_TYPE_INSTANCE_HOOK(
    ArmorContainerValidationIsItemAllowedInSlotHook,
    ll::memory::HookPriority::Normal,
    ArmorContainerValidation,
    &ArmorContainerValidation::$isItemAllowedInSlot,
    bool,
    ContainerScreenContext const& screenContext,
    int const                     slot,
    ItemStackBase const&          item,
    int const                     amount,
    bool                          isResult
) {
    if (!item.isNull() && item.mCount > 0) {
        if (auto const eq = EquippableComponent::get(item)) {
            if (screenContext.mPlayer && !eq->canBeEquippedBy(*screenContext.mPlayer)) {
                return false;
            }
        }
    }
    return origin(screenContext, slot, item, amount, isResult);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    MobHurtArmorSlotsHook,
    ll::memory::HookPriority::Normal,
    Mob,
    &Mob::$hurtArmorSlots,
    void,
    ActorDamageSource const& source,
    int                      damage,
    std::bitset<5> const     hurtSlots
) {
    std::bitset<5> filtered = hurtSlots;
    for (size_t i = 0; i < 5; ++i) {
        if (filtered.test(i)) {
            auto const slot = static_cast<SharedTypes::Legacy::ArmorSlot>(i);

            ItemStack const& armor = getArmor(slot);
            if (!armor.isNull() && armor.mCount > 0) {
                if (auto const eq = EquippableComponent::get(armor)) {
                    if (!eq->damageOnHurt) {
                        filtered.reset(i);
                    }
                }
            }
        }
    }

    origin(source, damage, filtered);
}

} // namespace companion
