#pragma once

#include "companion/component/types/EquippableComponent.h"

#include <mc/world/containers/ContainerEnumName.h>
#include <mc/world/gamemode/InteractionResult.h>
#include <mc/world/item/HandSlot.h>

class Player;
class Vec3;
class ItemStack;

namespace companion {

ll::Expected<> registerWearableHook();
void           unregisterWearableHook();

ll::Expected<> registerArmorStandSwapHook();
void           unregisterArmorStandSwapHook();

enum class EquipmentUseResult { Unhandled, Blocked, Equipped };

class EquippableBehavior final {
public:
    static EquipmentUseResult tryEquip(ItemStack& item, Player& player, ItemStack& equipped);
    [[nodiscard]] static std::optional<InteractionResult> tryInteract(Player& player, Actor& actor, HandSlot hand);

    static void playSoundEvent(Player& player, SoundEvent const& sound, Vec3 const& pos);

    static bool               allowsContainerItem(ContainerEnumName name, ItemStackBase const& item, Player* player);
    [[nodiscard]] static bool allowsDurabilityDamage(ItemStackBase const& item);
};

} // namespace companion
