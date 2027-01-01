#pragma once

#include "companion/component/ItemComponent.h"

namespace companion {

struct Compostable {
    enum class Provider { Constant, AlwaysAddOne, Low, LowMedium, Medium, MediumHigh };

    Provider mProvider = Provider::Constant;
    float    mLayers   = 0.0f;

    MYCOMPANION_NDAPI bool usesRandom(int currentLevel) const;
    MYCOMPANION_NDAPI int  resolveLayers(int currentLevel, int randomPercent) const;

    MYCOMPANION_NDAPI CompoundTagVariant toNbt() const;
};

/**
 * @brief Composter interaction component `minecraft:compostable`.
 *
 * @details Enables composting this item by players and native automation. Each consumed item
 * contributes the resolved number of layers, clamped to the composter's level limit of seven.
 * Zero layers still consume the item. Full/ready composters retain their native behavior.
 *
 * ### Supported parameters:
 * - `layers` (finite number or string, required): Rounded to the nearest whole layer;
 *   negative results become zero. The following built-in providers are supported:
 *   minecraft:compostable/always_add_one, minecraft:compostable/low,
 *   minecraft:compostable/low_medium, minecraft:compostable/medium,
 *   minecraft:compostable/medium_high.
 *
 * ### Bedrock adaptation:
 * - Built-in providers use Bedrock's world random generator: 30/50/65/85 percent respectively,
 *   with a guaranteed first layer. A constant does not receive that first-layer exception.
 * - Bedrock has no Java context-int-provider registry; other provider IDs are rejected.
 * - Item consumption, sounds, particles and the ready-compost tick remain native operations.
 * - Automation follows Bedrock: hoppers (including minecarts), droppers and crafters;
 *   farmers retain their native seed selection. Dispensers retain their ordinary dispensing behavior.
 * - Removing this component restores the item's ordinary Bedrock composting rules.
 *
 * ### Command examples:
 * @code
 * /give @s diamond[compostable={layers:3.0f}]
 * /give @s cobblestone[compostable={layers:"minecraft:compostable/low"}]
 * @endcode
 */
class CompostableComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "compostable";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant>  normalize(CompoundTagVariant const& raw) const override;
    MYCOMPANION_NDAPI static std::optional<Compostable> get(ItemStackBase const& stack);
};

} // namespace companion
