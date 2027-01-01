#pragma once

#include "companion/component/ItemComponent.h"

namespace companion {

/**
 * @brief Repair cost penalty component `minecraft:repair_cost` (Java Edition 1.20.5+).
 *
 * @details Controls the prior work penalty (additional experience level cost) required when
 * repairing, combining, or renaming the item in an anvil. Each anvil operation normally increases
 * this value exponentially in vanilla gameplay.
 * Directly synchronized with native `ItemStackBase::setRepairCost` and `ItemStackBase::getRepairCost`.
 *
 * ### Supported parameters:
 * - `<integer>` (integer in range 0..INT32_MAX):
 *   The repair cost penalty in experience levels.
 *
 * ### Unsupported parameters:
 * - None. All features of this component are fully supported.
 *
 * ### Command examples:
 * @code
 * /give @s diamond_sword[repair_cost=5]
 * /give @s bow[repair_cost=0]
 * @endcode
 */
class RepairCostComponent final : public IntRangeComponent {
public:
    static constexpr std::string_view Id = "repair_cost";

    MYCOMPANION_API RepairCostComponent();

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_API void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override;

    MYCOMPANION_API void remove(ItemStackBase& stack) const override;
    MYCOMPANION_NDAPI std::optional<CompoundTagVariant> readValue(ItemStackBase const& stack) const override;
    MYCOMPANION_NDAPI bool matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const override;

    MYCOMPANION_NDAPI static std::optional<int> get(ItemStackBase const& stack);
};

} // namespace companion
