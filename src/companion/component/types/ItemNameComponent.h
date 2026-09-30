#pragma once

#include "companion/component/ItemComponent.h"

namespace companion {

/**
 * @brief Base item name component `minecraft:item_name` (Java Edition 1.20.5+).
 *
 * @details Defines the default name of the item. Unlike `custom_name`, `item_name` is rendered
 * without italics by default and cannot be altered or cleared by renaming on an anvil.
 * Used for creating custom items with clean default names.
 * Stored in `mUserData["mycompanion:components"]["item_name"]`.
 *
 * ### Supported parameters:
 * - `<raw text>` (string | object | array):
 *   Raw JSON Text Component or string defining the item name. Supports text properties:
 *   `text`, `color` (standard named colors or hex values `#RRGGBB` mapped to the Bedrock palette),
 *   `bold` (`§l`), `italic` (`§o`), and `obfuscated` (`§k`).
 *
 * ### Unsupported parameters:
 * - `underlined`, `strikethrough`:
 *   - **Status**: [No plans to support] (Bedrock formatting codes `§n` and `§m` represent colors, not text styles).
 *
 * ### Command examples:
 * @code
 * /give @s wooden_sword[item_name='"Practice Sword"']
 * /give @s stick[item_name='{"text":"Magic Wand","color":"purple"}']
 * @endcode
 */
class ItemNameComponent final : public TextValueComponent {
public:
    static constexpr std::string_view kId = "item_name";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] static CompoundTagVariant const* get(ItemStackBase const& stack) { return read(stack, kId); }
};

} // namespace companion
