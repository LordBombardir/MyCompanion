#pragma once

#include <mc/deps/shared_types/legacy/EquipmentSlot.h>
#include <mc/deps/shared_types/legacy/actor/ArmorSlot.h>

#include <optional>

namespace companion {

[[nodiscard]] std::optional<SharedTypes::Legacy::ArmorSlot> toArmorSlot(SharedTypes::Legacy::EquipmentSlot slot);
[[nodiscard]] SharedTypes::Legacy::EquipmentSlot            toEquipmentSlot(SharedTypes::Legacy::ArmorSlot slot);

} // namespace companion
