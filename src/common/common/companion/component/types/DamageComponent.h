#pragma once

#include "companion/component/ItemComponent.h"

namespace companion {

/**
 * @brief Durability damage component `minecraft:damage` (Java Edition 1.20.5+).
 *
 * @details Sets the amount of durability damage the item has sustained. A value of 0 means
 * undamaged; higher values indicate greater wear (closer to breaking).
 * Directly mapped to native `ItemStackBase::setDamageValue` and `ItemStackBase::getDamageValue`.
 *
 * ### Supported parameters:
 * - `<integer>` (integer in range 0..32767):
 *   The durability damage points currently applied to the item.
 *
 * ### Unsupported parameters:
 * - None. All features of this component are fully supported.
 *
 * ### Command examples:
 * @code
 * /give @s diamond_sword[damage=500]
 * /give @s elytra[damage=431]
 * @endcode
 */
class DamageComponent final : public IntRangeComponent {
public:
    static constexpr std::string_view Id = "damage";

    MYCOMPANION_API DamageComponent();

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_API void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override;

    MYCOMPANION_API void remove(ItemStackBase& stack) const override;
    MYCOMPANION_NDAPI std::optional<CompoundTagVariant> readValue(ItemStackBase const& stack) const override;
    MYCOMPANION_NDAPI bool matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const override;

    MYCOMPANION_NDAPI static std::optional<int> get(ItemStackBase const& stack);
};

} // namespace companion
