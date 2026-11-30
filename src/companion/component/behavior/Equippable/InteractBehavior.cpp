#include "companion/component/behavior/Equippable/EquipmentAccess.h"
#include "companion/component/behavior/Equippable/EquippableBehavior.h"

#include <mc/deps/core/string/HashedString.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/gamemode/InteractionResult.h>
#include <mc/world/item/enchanting/Enchant.h>
#include <mc/world/item/enchanting/EnchantUtils.h>
#include <mc/world/level/GameType.h>
#include <mc/world/level/Level.h>

namespace companion {

std::optional<InteractionResult> EquippableBehavior::tryInteract(Player& player, Actor& actor, HandSlot hand) {
    if (actor.isPlayer() || !actor.isAlive()) {
        return std::nullopt;
    }

    ItemStack const& inHand      = player.getItemInHandSlot(hand);
    auto const       setHandItem = [&](ItemStack const& stack) {
        if (hand == HandSlot::Offhand) player.setOffhandSlot(stack);
        else player.setSelectedItem(stack);
    };

    // can_be_sheared: If player holds shears and target is wearing a shearable item
    static HashedString const kShears{"minecraft:shears"};
    if (!inHand.isNull() && inHand.mItem && inHand.isInstance(kShears, false)) {
        for (int i = 0; i < 5; ++i) {
            auto const armorSlot = static_cast<SharedTypes::Legacy::ArmorSlot>(i);

            ItemStack const& armor = actor.getArmor(armorSlot);
            if (!armor.isNull() && armor.mCount > 0) {
                if (auto const eq = EquippableComponent::get(armor)) {
                    if (eq->canBeSheared) {
                        bool const hasBinding = EnchantUtils::hasEnchant(Enchant::Type::CurseOfBinding, armor);
                        if (!hasBinding || player.getPlayerGameType() == GameType::Creative) {
                            if (player.getPlayerGameType() != GameType::Creative) {
                                ItemStack shearsCopy = inHand;
                                shearsCopy.hurtAndBreak(1, &player);
                                setHandItem(shearsCopy);
                            }

                            EquippableBehavior::playSoundEvent(player, eq->shearingSound, actor.getPosition());

                            ItemStack dropped = armor;
                            actor.setArmor(armorSlot, ItemStack::EMPTY_ITEM());

                            if (!player.getLevel().isClientSide()) {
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

    // equip_on_interact: If player holds an item with equip_on_interact == true
    if (!inHand.isNull() && inHand.mCount > 0) {
        if (auto const eq = EquippableComponent::get(inHand)) {
            if (eq->equipOnInteract && eq->canBeEquippedBy(actor)) {
                if (auto const* current = EquipmentAccess::getItem(actor, eq->slot)) {
                    ItemStack const& currentEquipment = *current;
                    if (currentEquipment.isNull() || currentEquipment.mCount == 0) {
                        if (eq->slot == SharedTypes::Legacy::EquipmentSlot::Saddle
                            && player.getLevel().isClientSide()) {
                            // Send the interaction to the server without executing entity events in prediction.
                            InteractionResult result{};
                            result.mSuccess = true;
                            result.mSwing   = true;
                            return result;
                        }

                        ItemStack toEquip = inHand.clone();

                        toEquip.mCount = 1;
                        if (!EquipmentAccess::setItem(actor, eq->slot, toEquip)) {
                            return std::nullopt;
                        }

                        if (player.getPlayerGameType() != GameType::Creative) {
                            ItemStack handCopy = inHand;
                            handCopy.remove(1);

                            setHandItem(handCopy);
                        }

                        EquippableBehavior::playSoundEvent(player, eq->equipSound, actor.getPosition());

                        InteractionResult result{};
                        result.mSuccess = true;
                        result.mSwing   = true;
                        return result;
                    }
                }
            }
        }
    }

    return std::nullopt;
}

} // namespace companion
