#pragma once

#include "companion/component/ItemComponent.h"

namespace companion {

/**
 * @brief Maximum stack size component `minecraft:max_stack_size` (Java Edition 1.20.5+).
 *
 * @details Overrides the maximum stack size of the item stack within the standard Java Edition range of 1..99.
 * Allows creating items that cannot be stacked (size 1) or items with custom stack limits (e.g. 16, 64, 99).
 * Hooked via `Item::getMaxStackSize` in `ItemHooks.cpp`.
 *
 * ### Supported parameters:
 * - `<integer>` (integer in range 1..99):
 *   The maximum number of items that can be stacked together.
 *
 * ### Unsupported parameters:
 * - None. All features of this component are fully supported.
 *
 * ### Command examples:
 * @code
 * /give @s diamond[max_stack_size=1]
 * /give @s potion[max_stack_size=16]
 * /give @s golden_apple[max_stack_size=99]
 * @endcode
 */
class MaxStackSizeComponent final : public IntRangeComponent {
public:
    static constexpr std::string_view Id = "max_stack_size";

    MaxStackSizeComponent() : IntRangeComponent(1, 99) {}

    [[nodiscard]] std::string_view getId() const override { return Id; }

    [[nodiscard]] static std::optional<int> get(ItemStackBase const& stack) { return readInt(stack, Id); }
    MYCOMPANION_NDAPI std::optional<CompoundTagVariant> readValue(ItemStackBase const& stack) const override;
    MYCOMPANION_NDAPI bool matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const override;
};

} // namespace companion
