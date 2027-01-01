#pragma once

#include "companion/component/ItemComponent.h"

namespace companion {

/**
 * @brief Custom display name component `minecraft:custom_name` (Java Edition 1.20.5+).
 *
 * @details Sets a custom display name on the item stack. In Java Edition, custom names are rendered
 * in italics by default (which is converted to section sign formatting codes `§` for Bedrock Edition).
 * When present, this name overrides the item's default hover name.
 * Directly synchronized with native `ItemStackBase::setCustomName` and `ItemStackBase::resetHoverName`.
 *
 * ### Supported parameters:
 * - `<raw text>` (string | object | array):
 *   Raw JSON Text Component or string defining the name. Supports text properties:
 *   `text`, `color` (standard named colors or hex values `#RRGGBB` mapped to the Bedrock palette),
 *   `bold` (`§l`), `italic` (`§o`), and `obfuscated` (`§k`).
 *
 * ### Unsupported parameters:
 * - `underlined`, `strikethrough`:
 *   - **Status**: [No plans to support] (Bedrock formatting codes `§n` and `§m` represent colors, not text styles).
 * - `hoverEvent`, `clickEvent`:
 *   - **Status**: [No plans to support] (interactive events are not supported in item names in Bedrock client).
 *
 * ### Command examples:
 * @code
 * /give @s diamond_sword[custom_name='"Excalibur"']
 * /give @s bow[custom_name='{"text":"Flaming Bow","color":"red","bold":true}']
 * @endcode
 */
class CustomNameComponent final : public TextValueComponent {
public:
    static constexpr std::string_view Id = "custom_name";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override;

    void                                            remove(ItemStackBase& stack) const override;
    [[nodiscard]] std::optional<CompoundTagVariant> readValue(ItemStackBase const& stack) const override;
    [[nodiscard]] bool matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const override;

    MYCOMPANION_NDAPI static std::optional<std::string> get(ItemStackBase const& stack);
};

} // namespace companion
