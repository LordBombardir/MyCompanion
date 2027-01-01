#include "companion/component/behavior/Equippable/SlotUtils.h"

namespace companion {

std::optional<SharedTypes::Legacy::ArmorSlot> toArmorSlot(SharedTypes::Legacy::EquipmentSlot slot) {
    using SharedTypes::Legacy::ArmorSlot;
    using SharedTypes::Legacy::EquipmentSlot;

    switch (slot) {
    case EquipmentSlot::Head:
        return ArmorSlot::Head;
    case EquipmentSlot::Torso:
        return ArmorSlot::Torso;
    case EquipmentSlot::Legs:
        return ArmorSlot::Legs;
    case EquipmentSlot::Feet:
        return ArmorSlot::Feet;
    case EquipmentSlot::Body:
        return ArmorSlot::Body;
    default:
        return std::nullopt;
    }
}

SharedTypes::Legacy::EquipmentSlot toEquipmentSlot(SharedTypes::Legacy::ArmorSlot slot) {
    using SharedTypes::Legacy::ArmorSlot;
    using SharedTypes::Legacy::EquipmentSlot;

    switch (slot) {
    case ArmorSlot::Head:
        return EquipmentSlot::Head;
    case ArmorSlot::Torso:
        return EquipmentSlot::Torso;
    case ArmorSlot::Legs:
        return EquipmentSlot::Legs;
    case ArmorSlot::Feet:
        return EquipmentSlot::Feet;
    case ArmorSlot::Body:
        return EquipmentSlot::Body;
    default:
        return EquipmentSlot::None;
    }
}

} // namespace companion
