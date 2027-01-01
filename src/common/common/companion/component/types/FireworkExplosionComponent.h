#pragma once

#include "companion/component/ItemComponent.h"
#include "companion/component/structs/FireworkExplosion.h"

namespace companion {

/**
 * @brief Firework star effect component `minecraft:firework_explosion`.
 *
 * @details Synchronizes with Bedrock's native `FireworksItem` compound and the star's color.
 * Native crafting, explosion effects and tooltips read these fields without a custom renderer.
 *
 * ### Supported parameters:
 * - `shape` (string, default `small_ball`): small_ball, large_ball, star, creeper or burst.
 * - `colors`, `fade_colors` (list<RGB>, default `[]`): Packed RGB/ARGB integers or RGB fractions.
 * - `has_trail`, `has_twinkle` (bool, default `false`): Trail and flicker effects.
 *
 * ### Bedrock adaptation:
 * - Bedrock explosions use 16 palette colors. RGB values are converted to the nearest native
 *   color; the original canonical RGB description remains in the component's NBT.
 * - Adding this component does not turn an arbitrary item into a firework star.
 *
 * ### Command examples:
 * @code
 * /give @s firework_star[firework_explosion={shape:star,colors:[0xFF0000],has_trail:true}]
 * @endcode
 */
class FireworkExplosionComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "firework_explosion";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    MYCOMPANION_API void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override;
    MYCOMPANION_API void remove(ItemStackBase& stack) const override;

    MYCOMPANION_NDAPI std::optional<CompoundTagVariant> readValue(ItemStackBase const& stack) const override;
    MYCOMPANION_NDAPI bool matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const override;
    MYCOMPANION_NDAPI static std::optional<FireworkExplosion> get(ItemStackBase const& stack);
};

} // namespace companion
