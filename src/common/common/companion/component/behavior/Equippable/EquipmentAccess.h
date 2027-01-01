#pragma once

#include <mc/deps/shared_types/legacy/EquipmentSlot.h>

class Actor;
class ContainerScreenContext;
class ItemStack;

namespace companion {

class EquipmentAccess final {
public:
    static Actor*           getOwner(ContainerScreenContext const& context);
    static bool             hasSaddleSlot(Actor const& actor);
    static ItemStack const* getItem(Actor const& actor, SharedTypes::Legacy::EquipmentSlot slot);
    static bool             setItem(Actor& actor, SharedTypes::Legacy::EquipmentSlot slot, ItemStack const& item);
};

} // namespace companion
