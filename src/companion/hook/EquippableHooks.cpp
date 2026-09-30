#include "companion/component/types/EquippableComponent.h"
#include "companion/component/types/UseCooldownComponent.h"
#include "companion/hook/util/SlotUtils.h"

#include <ll/api/memory/Hook.h>

#include <mc/deps/core/string/HashedString.h>
#include <mc/deps/shared_types/legacy/LevelSoundEvent.h>
#include <mc/deps/shared_types/legacy/actor/ArmorSlot.h>
#include <mc/sound/SoundEventIdentifier.h>
#include <mc/world/Container.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/ArmorStand.h>
#include <mc/world/actor/Mob.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/containers/ContainerEnumName.h>
#include <mc/world/containers/FullContainerName.h>
#include <mc/world/containers/controllers/ItemAddType.h>
#include <mc/world/containers/controllers/ItemSetType.h>
#include <mc/world/gamemode/InteractionResult.h>
#include <mc/world/inventory/network/ContainerScreenContext.h>
#include <mc/world/inventory/network/SparseContainer.h>
#include <mc/world/inventory/simulation/validation/ArmorContainerValidation.h>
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

namespace {

// clang-format off
void playSoundEvent(Player& player, SoundEvent const& sound, Vec3 const& pos) {
    auto const& id = sound.soundId;
    if (std::holds_alternative<SharedTypes::Legacy::LevelSoundEvent>(id)) {
        player.playPredictiveSynchronizedSound(std::get<SharedTypes::Legacy::LevelSoundEvent>(id), pos, -1, false);
    } else if (std::holds_alternative<std::string>(id)) {
        auto const& str = std::get<std::string>(id);
        if (!str.empty()) {
            player.playPredictiveSynchronizedSound(*reinterpret_cast<::SoundEventIdentifier const*>(&id), pos, -1, false);
        }
    }
}
// clang-format on

} // namespace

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
    if (auto const cd = UseCooldownComponent::get(item)) {
        HashedString const category =
            cd->cooldownGroup ? HashedString(*cd->cooldownGroup) : HashedString(item.getRawNameId());
        if (player.getItemCooldownLeft(category) > 0) {
            return item;
        }
    }

    if (auto const eq = EquippableComponent::get(item)) {
        if (eq->swappable) {
            if (!eq->canBeEquippedBy(player)) {
                return item;
            }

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
                    ItemStack toEquip = item.clone();
                    toEquip.mCount    = 1;

                    if (item.mCount <= 1) {
                        ItemStack swappedToHand = currentArmor.isNull() ? ItemStack::EMPTY_ITEM() : currentArmor;
                        player.setArmor(*armorSlot, toEquip);
                        item = swappedToHand;
                    } else {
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

                    playSoundEvent(player, eq->equipSound, player.getPosition());

                    if (auto const cd = UseCooldownComponent::get(toEquip)) {
                        int const          durationTicks = static_cast<int>(std::round(cd->seconds * 20.0f));
                        HashedString const category =
                            cd->cooldownGroup ? HashedString(*cd->cooldownGroup) : HashedString(toEquip.getRawNameId());
                        player.startItemCooldown(category, durationTicks, true);
                    }

                    return item;
                }
            }
        }
    }

    auto const cd       = UseCooldownComponent::get(item);
    auto const category = cd
                            ? (cd->cooldownGroup ? HashedString(*cd->cooldownGroup) : HashedString(item.getRawNameId()))
                            : HashedString();

    auto& result = origin(item, player, handSlot);

    if (cd) {
        int const durationTicks = static_cast<int>(std::round(cd->seconds * 20.0f));
        player.startItemCooldown(category, durationTicks, true);
    }

    return result;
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

                            playSoundEvent(*this, eq->shearingSound, actor.getPosition());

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

                        playSoundEvent(*this, eq->equipSound, actor.getPosition());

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
// Direct inventory moving (cursor drop, shift-click auto-place, transaction validation)
// ============================================================================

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
    if (name.mName == ContainerEnumName::ArmorContainer || name.mName == ContainerEnumName::OffhandContainer) {
        if (!item.isNull() && item.mCount > 0) {
            if (auto const eq = EquippableComponent::get(item)) {
                if (context.mPlayer && !eq->canBeEquippedBy(*context.mPlayer)) {
                    return ItemSetType::None;
                }
            }
        }
    }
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
    if (openContainerNetId.mName == ContainerEnumName::ArmorContainer
        || openContainerNetId.mName == ContainerEnumName::OffhandContainer) {
        if (!item.isNull() && item.mCount > 0) {
            if (auto const eq = EquippableComponent::get(item)) {
                if (context.mPlayer && !eq->canBeEquippedBy(*context.mPlayer)) {
                    return ItemAddType::None;
                }
            }
        }
    }
    return origin(context, openContainerNetId, slot, item, amount);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    SparseContainerGetAvailableSetCountHook,
    ll::memory::HookPriority::Normal,
    SparseContainer,
    &SparseContainer::getAvailableSetCount,
    int,
    ContainerScreenContext const& context,
    FullContainerName const&      name,
    int                           slot,
    ItemStackBase const&          item
) {
    if (name.mName == ContainerEnumName::ArmorContainer || name.mName == ContainerEnumName::OffhandContainer) {
        if (!item.isNull() && item.mCount > 0) {
            if (auto const eq = EquippableComponent::get(item)) {
                if (context.mPlayer && !eq->canBeEquippedBy(*context.mPlayer)) {
                    return 0;
                }
            }
        }
    }
    return origin(context, name, slot, item);
}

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

} // namespace companion
