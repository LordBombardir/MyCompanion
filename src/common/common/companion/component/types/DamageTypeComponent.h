#pragma once

#include "companion/component/ItemComponent.h"

#include <mc/deps/shared_types/legacy/actor/ActorDamageCause.h>

namespace companion {

/**
 * @brief Melee damage cause component `minecraft:damage_type`.
 *
 * @details Changes the native damage cause of direct attacks made with this item in the main hand.
 * The attacker's attribution, original damage amount and native damage processing are preserved.
 *
 * ### Supported parameters:
 * - `<string>`: A Bedrock damage cause, with an optional minecraft: prefix.
 *   For example: entity_attack, projectile, fire, fire_tick, lava, campfire, magic or freezing.
 *
 * ### Bedrock adaptation:
 * - Names resolve through Bedrock's damage-cause registry; Java-only damage IDs are rejected.
 * - This component changes direct melee attacks, not independently spawned projectiles or thorns.
 * - Cause-specific armor reduction, immunity and death messages follow Bedrock rules.
 *
 * ### Command examples:
 * @code
 * /give @s diamond_sword[damage_type="minecraft:campfire"]
 * @endcode
 */
class DamageTypeComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "damage_type";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;
    MYCOMPANION_NDAPI static std::optional<SharedTypes::Legacy::ActorDamageCause> get(ItemStackBase const& stack);
};

} // namespace companion
