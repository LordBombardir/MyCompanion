#pragma once

#include "companion/component/ItemComponent.h"
#include "companion/component/util/NbtUtils.h"

#include <mc/world/item/ItemStackBase.h>

namespace companion {

/**
 * @brief Unbreakable item component `minecraft:unbreakable` (Java Edition 1.20.5+).
 *
 * @details Prevents the item from losing durability points through any gameplay mechanism
 * (attacking, mining blocks, taking damage while worn, or gliding).
 * Synchronized with the native Bedrock unbreakable property via `ItemStackBase::setUnbreakable(true/false)`.
 *
 * ### Supported parameters:
 * - `<unit>` (empty compound `{}`):
 *   Unit component; takes no mandatory parameters.
 *
 * ### Unsupported parameters:
 * - None. All features of this component are fully supported.
 *
 * ### Command examples:
 * @code
 * /give @s netherite_sword[unbreakable={}]
 * /give @s elytra[unbreakable={}]
 * @endcode
 */
class UnbreakableComponent final : public UnitComponent {
public:
    static constexpr std::string_view Id = "unbreakable";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override {
        UnitComponent::apply(stack, value);
        stack.setUnbreakable(true);
    }

    void remove(ItemStackBase& stack) const override {
        UnitComponent::remove(stack);
        stack.setUnbreakable(false);
    }

    [[nodiscard]] std::optional<CompoundTagVariant> readValue(ItemStackBase const& stack) const override {
        if (has(stack)) {
            return CompoundTagVariant::object();
        }

        return std::nullopt;
    }

    [[nodiscard]] static bool has(ItemStackBase const& stack) {
        if (auto const* flag = stack.mUserData ? nbt::find(*stack.mUserData, "Unbreakable") : nullptr) {
            return nbt::asInteger(*flag).value_or(0) != 0;
        }

        return isPresent(stack, Id);
    }
};

} // namespace companion
