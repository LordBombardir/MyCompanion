#pragma once

#include "companion/component/ItemComponent.h"

namespace companion {

struct Enchantable {
    int mValue = 1;

    MYCOMPANION_NDAPI CompoundTagVariant toNbt() const;
};

/**
 * @brief Enchantability component `minecraft:enchantable`.
 *
 * @details Describes the enchantability of an individual stack. A higher value allows
 * more expensive enchantments to be selected; applicable enchantments follow Bedrock's rules.
 *
 * ### Supported parameters:
 * - `value` (positive integer, required): Enchantability in [1, INT32_MAX].
 *
 * ### Bedrock adaptation:
 * - The value is stored on the stack, independently of the shared Item definition.
 * - Enchantment identifiers, costs and compatibility use Bedrock's enchantment registry.
 * - Table offers and native random enchanting read this stack's value. Bookcases,
 *   the player's enchantment seed, lapis/experience costs and result recipes remain native.
 * - The item must have applicable Bedrock enchantments. This component does not turn
 *   an unrelated item into a sword, tool or armor enchantment category.
 * - Already enchanted items retain the native restriction against table re-enchanting.
 * - A separate enchantments component is not required: Bedrock supplies native item defaults.
 * - Removing the component restores the Item definition's enchantability.
 *
 * ### Command examples:
 * @code
 * /give @s elytra[enchantable={value:15}]
 * @endcode
 */
class EnchantableComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "enchantable";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant>  normalize(CompoundTagVariant const& raw) const override;
    MYCOMPANION_NDAPI static std::optional<Enchantable> get(ItemStackBase const& stack);
};

} // namespace companion
