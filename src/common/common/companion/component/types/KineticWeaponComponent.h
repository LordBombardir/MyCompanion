#pragma once

#include "companion/component/ItemComponent.h"
#include "companion/component/structs/KineticWeapon.h"

namespace companion {

/**
 * @brief Charge attack configuration component `minecraft:kinetic_weapon`.
 *
 * @details Describes the delay, conditions, presentation and damage multiplier of a charge attack.
 * Runtime use and native damage-system integration are supplied by the component's behavior.
 *
 * ### Supported parameters:
 * - `delay_ticks` (int, optional): Defaults to 0; range 0-65535.
 * - `damage_conditions`, `dismount_conditions`, `knockback_conditions` (compound, optional):
 *   Each requires max_duration_ticks (int, 0-32767), and accepts min_speed and min_relative_speed
 *   (finite floats, default 0). An absent condition disables its effect.
 * - `forward_movement` (finite float, optional): Defaults to 0.
 * - `damage_multiplier` (finite float, optional): Defaults to 1.
 * - `sound`, `hit_sound` (sound event, optional): A string or {sound_id:string,range:float}.
 *
 * ### Bedrock adaptation:
 * - Delays fit the native unsigned 16-bit timer; condition durations fit 0-32767.
 *   Native negative condition durations select unlimited effects instead of a finite timer.
 * - Java contact_cooldown_ticks is unavailable; native repeated-contact timing is retained.
 * - Charge attacks use the main hand, as required by Bedrock's native kinetic ray.
 *   Other native actions in the offhand are retained. An optional use_cooldown
 *   starts after a successful release; canceling the use or disabling the mod does not start it.
 *
 * ### Command examples:
 * @code
 * /give @s amethyst_shard[kinetic_weapon={damage_conditions:{max_duration_ticks:120}}]
 * @endcode
 */
class KineticWeaponComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "kinetic_weapon";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant>    normalize(CompoundTagVariant const& raw) const override;
    MYCOMPANION_NDAPI static std::optional<KineticWeapon> get(ItemStackBase const& stack);
};

} // namespace companion
