#pragma once

#include "companion/component/ItemComponent.h"

#include <limits>

namespace companion {

/**
 * @brief Maximum durability component `minecraft:max_damage` (Java Edition 1.20.5+).
 *
 * @details Overrides the maximum durability of an item. In Bedrock Edition, item damage and
 * durability are natively represented using 16-bit integers (`short`), restricting the supported
 * range to `1..32767`.
 * Hooked via `Item::getMaxDamage` in `ItemHooks.cpp`.
 *
 * ### Supported parameters:
 * - `<integer>` (integer in range 1..32767):
 *   The maximum durability points of the item.
 *
 * ### Unsupported parameters:
 * - Values > 32767:
 *   - **Status**: [No plans to support] (hardware/engine limitation of the Bedrock Edition 16-bit damage
 * representation).
 *
 * ### Command examples:
 * @code
 * /give @s diamond_sword[max_damage=3000]
 * /give @s wooden_pickaxe[max_damage=500]
 * @endcode
 */
class MaxDamageComponent final : public IntRangeComponent {
public:
    static constexpr std::string_view Id = "max_damage";

    MaxDamageComponent() : IntRangeComponent(1, std::numeric_limits<short>::max()) {}

    [[nodiscard]] std::string_view getId() const override { return Id; }

    [[nodiscard]] static std::optional<int> get(ItemStackBase const& stack) { return readInt(stack, Id); }
    MYCOMPANION_NDAPI std::optional<CompoundTagVariant> readValue(ItemStackBase const& stack) const override;
    MYCOMPANION_NDAPI bool matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const override;
};

} // namespace companion
