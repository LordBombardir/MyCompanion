#pragma once

#include "companion/component/ItemComponent.h"

#include <string>
#include <vector>

namespace companion {

/**
 * @brief Parsed configuration of the `minecraft:tooltip_display` component.
 */
struct TooltipDisplay {
    bool                     hideTooltip = false;
    std::vector<std::string> hiddenComponents; // component ids as written by the user
};

/**
 * @brief Tooltip visibility control component `minecraft:tooltip_display` (Java Edition 1.21.2+).
 *
 * @details Replaces the deprecated `show_in_tooltip` boolean parameter on individual components
 * (such as `unbreakable`, `enchantments`, `attribute_modifiers`). Provides centralized control over
 * whether the item's entire tooltip is hidden, or specific component sections are omitted.
 *
 * ### Supported parameters:
 * - `hide_tooltip` (bool, default `false`):
 *   If `true`, hides the entire hover tooltip for this item in inventories and containers.
 * - `hidden_components` (list<string>, default `[]`):
 *   List of component identifiers whose corresponding tooltip lines should be suppressed
 *   (e.g., `["minecraft:unbreakable", "minecraft:lore"]`).
 *
 * ### Unsupported parameters:
 * - Selective suppression of native Bedrock UI tooltip sections for arbitrary items:
 *   - **Status**: [In development] (`hide_tooltip` is fully functional; granular filtering of vanilla
 *     hardcoded Bedrock tooltip sections is currently in development). Preserved in NBT for round-trip compatibility.
 *
 * ### Command examples:
 * @code
 * /give @s diamond_sword[tooltip_display={hide_tooltip:true}]
 * /give @s iron_chestplate[tooltip_display={hidden_components:["minecraft:unbreakable","minecraft:lore"]}]
 * @endcode
 */
class TooltipDisplayComponent final : public ItemComponent {
public:
    static constexpr std::string_view kId = "tooltip_display";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    [[nodiscard]] static std::optional<TooltipDisplay> get(ItemStackBase const& stack);
};

} // namespace companion
