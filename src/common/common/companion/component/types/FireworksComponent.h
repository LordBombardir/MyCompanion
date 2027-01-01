#pragma once

#include "companion/component/ItemComponent.h"
#include "companion/component/structs/FireworkExplosion.h"

namespace companion {

struct Fireworks {
    int                            mFlightDuration = 1;
    std::vector<FireworkExplosion> mExplosions;

    MYCOMPANION_NDAPI CompoundTagVariant toNbt() const;
};

/**
 * @brief Firework rocket data component `minecraft:fireworks`.
 *
 * @details Writes native Bedrock `Fireworks.Flight` and `Fireworks.Explosions`.
 * Rocket use, dispenser launching, elytra propulsion and native tooltips use the same data.
 * Other item types retain their normal use action.
 *
 * ### Supported parameters:
 * - `flight_duration` (integer, default `1`): 0..127, stored as a native byte.
 * - `explosions` (list<compound>, default `[]`): Up to 256 FireworkExplosion descriptions.
 *   RGB colors are mapped to the nearest native Bedrock palette entry.
 *
 * ### Unsupported parameters:
 * - Negative Java flight durations:
 *   - **Status**: [No plans to support] Bedrock uses an unsigned flight byte; negative values
 *     would wrap to long flights rather than retain Java's signed-byte interpretation.
 *
 * ### Command examples:
 * @code
 * /give @s firework_rocket[fireworks={flight_duration:2,explosions:[{shape:creeper,colors:[0x00FF00]}]}]
 * @endcode
 */
class FireworksComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "fireworks";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    MYCOMPANION_API void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override;
    MYCOMPANION_API void remove(ItemStackBase& stack) const override;

    MYCOMPANION_NDAPI std::optional<CompoundTagVariant> readValue(ItemStackBase const& stack) const override;
    MYCOMPANION_NDAPI bool matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const override;
    MYCOMPANION_NDAPI static std::optional<Fireworks> get(ItemStackBase const& stack);
};

} // namespace companion
