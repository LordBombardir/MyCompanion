#pragma once

#include "companion/component/ItemComponent.h"

#include <mc/world/item/ItemColor.h>

namespace companion {

/**
 * @brief Dye color component `minecraft:dye`.
 *
 * @details Describes the color supplied by an individual stack when used as a dye.
 * It does not change the item's identifier, appearance or dyed_color tint.
 *
 * ### Supported parameters:
 * - `<string>` (string): One of `white`, `orange`, `magenta`, `light_blue`, `yellow`,
 *   `lime`, `pink`, `gray`, `light_gray`, `cyan`, `purple`, `blue`, `brown`, `green`,
 *   `red` or `black`.
 *
 * ### Bedrock adaptation:
 * - Typed access uses Bedrock's ItemColor values, whose order differs from Java's.
 * - `light_gray` maps to ItemColor::Silver; `gray` remains a separate color.
 * - The value belongs to the stack; the shared Item definition is not modified.
 * - Loom input validation, client preview and server pattern colors read the stack.
 * - Cauldron acceptance and mixing, banner pattern recipes and firework recipes
 *   read the stack's dye value while retaining Bedrock's native result rules.
 * - Sign interaction checks and text colors use the selected stack's dye value;
 *   Bedrock's text palette, permissions and item consumption remain native.
 * - Native actor dye interactions read the selected stack, preserving eligibility,
 *   the current-color check, synched actor data and item consumption.
 * - Armor dyeing uses Bedrock's cauldron mechanic. Ordinary recipes that require
 *   a particular item identifier continue to match that identifier, not this color.
 *
 * ### Command examples:
 * @code
 * /give @s blue_dye[dye="red"]
 * /give @s emerald[dye="light_gray"]
 * @endcode
 */
class DyeComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "dye";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    MYCOMPANION_NDAPI static std::optional<ItemColor>        get(ItemStackBase const& stack);
    MYCOMPANION_NDAPI static std::optional<ItemColor>        parse(std::string_view name);
    MYCOMPANION_NDAPI static std::optional<std::string_view> name(ItemColor color);
};

} // namespace companion
