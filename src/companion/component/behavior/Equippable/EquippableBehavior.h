#pragma once

#include "companion/component/types/EquippableComponent.h"

#include <mc/world/containers/ContainerEnumName.h>

class Player;
class Vec3;
class ItemStack;

namespace companion {

enum class EquipmentUseResult { Unhandled, Blocked, Equipped };

class EquippableBehavior final {
public:
    static EquipmentUseResult tryEquip(ItemStack& item, Player& player, ItemStack& equipped);
    static void               playSoundEvent(Player& player, SoundEvent const& sound, Vec3 const& pos);
    static bool               allowsContainerItem(ContainerEnumName name, ItemStackBase const& item, Player* player);
};

} // namespace companion
