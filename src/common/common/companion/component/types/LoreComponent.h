#pragma once

#include "companion/component/ItemComponent.h"

namespace companion {

/**
 * @brief Custom lore tooltip component `minecraft:lore` (Java Edition 1.20.5+).
 *
 * @details Appends descriptive lore lines to the item's tooltip. In Java Edition, lore lines
 * are formatted in purple and italic by default; in Bedrock Edition, lines are formatted
 * with section sign formatting codes `§` using @ref TextFormatter.
 * Backed by native `ItemStackBase::setCustomLore`.
 *
 * ### Supported parameters:
 * - `<list of text components>` (array of strings or JSON Text Component objects):
 *   Array of up to 256 lore lines. Each line supports text styling, color formatting,
 *   and styling flags (`bold`, `italic`, `obfuscated`).
 *
 * ### Unsupported parameters:
 * - None. All features of this component are fully supported.
 *
 * ### Command examples:
 * @code
 * /give @s diamond[lore=['"A sparkling gem."','"Found in deep caves."']]
 * /give @s iron_sword[lore=['{"text":"Forged in dragon fire","color":"dark_red","italic":true}']]
 * @endcode
 */
class LoreComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "lore";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    MYCOMPANION_API void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override;

    MYCOMPANION_API void remove(ItemStackBase& stack) const override;
    MYCOMPANION_NDAPI std::optional<CompoundTagVariant> readValue(ItemStackBase const& stack) const override;
    MYCOMPANION_NDAPI bool matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const override;
};

} // namespace companion
