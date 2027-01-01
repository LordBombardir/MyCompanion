#include "companion/component/behavior/Equippable/EquippableBehavior.h"

#include "companion/component/behavior/Equippable/EquipmentAccess.h"
#include "companion/component/types/EquippableComponent.h"
#include "companion/interop/PredictivePlayerSound.h"
#include "companion/network/sound/ServerRangedSoundSession.h"

#include <mc/deps/shared_types/legacy/LevelSoundEvent.h>
#include <mc/sound/SoundEventIdentifier.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/containers/ContainerEnumName.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/enchanting/Enchant.h>
#include <mc/world/item/enchanting/EnchantUtils.h>
#include <mc/world/level/GameType.h>
#include <mc/world/level/Level.h>

namespace companion {

bool EquippableBehavior::allowsDurabilityDamage(ItemStackBase const& item) {
    auto const equipment = EquippableComponent::get(item);
    return !equipment || equipment->damageOnHurt;
}

// clang-format off
void EquippableBehavior::playSoundEvent(Player& player, SoundEvent const& sound, Vec3 const& pos) {
    auto const& id = sound.mSoundId;
    if (sound.mRange) {
        if (auto const* event = std::get_if<SharedTypes::Legacy::LevelSoundEvent>(&id)) {
            ServerRangedSoundSession::play(player, *event, pos, *sound.mRange);
        } else if (auto const* name = std::get_if<std::string>(&id)) {
            ServerRangedSoundSession::playResource(player, *name, pos, *sound.mRange);
        }

        return;
    }

    if (std::holds_alternative<SharedTypes::Legacy::LevelSoundEvent>(id)) {
        playPredictiveSound(player, std::get<SharedTypes::Legacy::LevelSoundEvent>(id), pos);
    } else if (std::holds_alternative<std::string>(id)) {
        auto const& str = std::get<std::string>(id);
        if (!str.empty()) {
            static_assert(sizeof(::SoundEventIdentifier) == sizeof(id));
            playPredictiveSound(player, *reinterpret_cast<::SoundEventIdentifier const*>(&id), pos);
        }
    }
}
// clang-format on

EquipmentUseResult EquippableBehavior::tryEquip(ItemStack& item, Player& player, ItemStack& equipped) {
    if (item.isNull() || item.mCount == 0) {
        return EquipmentUseResult::Unhandled;
    }

    if (auto const eq = EquippableComponent::get(item)) {
        if (eq->swappable) {
            if (!eq->canBeEquippedBy(player)) {
                return EquipmentUseResult::Blocked;
            }

            if (auto const* current = EquipmentAccess::getItem(player, eq->slot)) {
                ItemStack const currentEquipment = *current;

                if (!currentEquipment.isNull() && currentEquipment.mCount > 0) {
                    if (currentEquipment.mItem.get() == item.mItem.get() && currentEquipment.matchesItem(item)) {
                        return EquipmentUseResult::Blocked;
                    }
                }

                bool const hasBinding = !currentEquipment.isNull() && currentEquipment.mCount > 0
                                     && EnchantUtils::hasEnchant(Enchant::Type::CurseOfBinding, currentEquipment);

                if (!hasBinding || player.getPlayerGameType() == GameType::Creative) {
                    ItemStack toEquip;

                    if (item.mCount <= 1) {
                        toEquip        = item.clone();
                        toEquip.mCount = 1;

                        ItemStack swappedToHand =
                            currentEquipment.isNull() ? ItemStack::EMPTY_ITEM() : currentEquipment;
                        if (!EquipmentAccess::setItem(player, eq->slot, toEquip)) {
                            return EquipmentUseResult::Blocked;
                        }

                        item = swappedToHand;
                    } else {
                        // Leave mNetIdVariant empty so the server allocates a fresh ServerNetId
                        // instead of duplicating the remaining hand stack's NetId.
                        static_cast<ItemStackBase&>(toEquip) = item;
                        toEquip.mCount                       = 1;

                        if (!EquipmentAccess::setItem(player, eq->slot, toEquip)) {
                            return EquipmentUseResult::Blocked;
                        }

                        if (player.getPlayerGameType() != GameType::Creative) {
                            item.remove(1);
                        }

                        if (!currentEquipment.isNull() && currentEquipment.mCount > 0) {
                            ItemStack copy = currentEquipment;
                            if (!player.add(copy)) {
                                if (!player.getLevel().isClientSide()) {
                                    player.drop(copy, false);
                                }
                            }
                        }
                    }

                    playSoundEvent(player, eq->equipSound, player.getPosition());

                    equipped = toEquip;
                    return EquipmentUseResult::Equipped;
                }
            }
        }
    }

    return EquipmentUseResult::Unhandled;
}

bool EquippableBehavior::allowsContainerItem(ContainerEnumName name, ItemStackBase const& item, Player* player) {
    if (name != ContainerEnumName::ArmorContainer && name != ContainerEnumName::OffhandContainer) return true;
    if (!item.isNull() && item.mCount > 0) {
        if (auto const eq = EquippableComponent::get(item)) return !player || eq->canBeEquippedBy(*player);
    }

    return true;
}

} // namespace companion
