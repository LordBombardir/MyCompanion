#pragma once

#include "mod/component/ItemComponent.h"

#include <mc/deps/shared_types/legacy/EquipmentSlot.h>

namespace companion {

struct Equippable {
    SharedTypes::Legacy::EquipmentSlot slot;
    bool                               dispensable     = true;
    bool                               swappable       = true;
    bool                               damageOnHurt    = true;
    bool                               equipOnInteract = false;
    bool                               canBeSheared    = false;
};

// minecraft:equippable={slot:<slot>, dispensable, swappable, damage_on_hurt, equip_on_interact, can_be_sheared, ...}
// Sound/asset fields are kept for round-trips but not used by Bedrock.
class EquippableComponent final : public ItemComponent {
public:
    static constexpr std::string_view kId = "equippable";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    [[nodiscard]] static std::optional<Equippable> get(ItemStackBase const& stack);

    // "head" -> Head, "chest" -> Torso, ...; std::nullopt for unknown names.
    [[nodiscard]] static std::optional<SharedTypes::Legacy::EquipmentSlot> parseSlot(std::string_view name);
};

} // namespace companion
