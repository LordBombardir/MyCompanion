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

/*
 * Bedrock 26.51 item tooltip section reference (checked against client 26.51.1).
 *
 * Bedrock has no common registry of tooltip section IDs. Native text is assembled by
 * ItemStackBase::getFormattedHovertext, Item::appendFormattedHovertext and item-specific handlers.
 * The minecraft:* IDs below are Java-style component selectors for this mod, with their Bedrock
 * counterparts described below. Filtering runs in the native section handlers, independently of locale.
 * The minecraft: prefix may be omitted when using a selector in hidden_components.
 *
 * Supported hidden_components selectors:
 * - minecraft:lore: custom description lines from display.Lore / getCustomLore().
 * - minecraft:enchantments: enchantment names and levels on equipment; Bedrock stores them in ench.
 * - minecraft:stored_enchantments: enchantments on enchanted books; Bedrock also uses ench, so these
 *   cannot be distinguished from equipment enchantments by the NBT tag name alone.
 * - minecraft:attribute_modifiers: attack damage, armor, armor toughness, knockback resistance and
 *   tool efficiency information supplied by native item handlers; not arbitrary Java attributes.
 * - minecraft:trim: armor trim pattern and material.
 * - minecraft:dyed_color: the dyed-item marker, e.g. on leather equipment; Bedrock uses customColor.
 * - minecraft:potion_contents: effect names, potency and duration for potions and tipped arrows.
 * - minecraft:suspicious_stew_effects: stew effects when the native game mode/visibility rules allow them.
 * - minecraft:ominous_bottle_amplifier: the Bad Omen level on an ominous bottle.
 * - minecraft:firework_explosion: firework star shape, colors, fade colors, trail and twinkle.
 * - minecraft:fireworks: rocket flight duration and its explosion descriptions.
 * - minecraft:jukebox_playable: music disc track description, including its artist/title.
 * - minecraft:instrument: the goat horn's sound variant.
 * - minecraft:written_book_content: written book author and copy generation.
 * - minecraft:banner_patterns: colored banner patterns, including patterns carried by shields.
 * - minecraft:pot_decorations: the pottery sherd decorations on a decorated pot.
 * - minecraft:map_id: filled map information such as zoom level, unknown-map state and locked state;
 *   this does not imply that Bedrock displays the numeric Java map ID.
 * - minecraft:container: the contained-item summary of a shulker box.
 * - minecraft:bundle_contents: the bundle contents/weight preview. Bedrock uses storage_item and
 *   bundle_interaction; both the classic and pocket graphical previews are suppressed.
 * - minecraft:sulfur_cube_content: the stored-block information on a bucket containing a sulfur cube.
 * - minecraft:can_break: the Adventure-mode block-breaking restrictions; Bedrock uses CanDestroy /
 *   minecraft:can_destroy rather than a native minecraft:can_break item component.
 * - minecraft:can_place_on: the Adventure-mode list of blocks on which the item may be placed.
 *
 * Bedrock-specific component IDs that also contribute tooltip lines:
 * - minecraft:item_lock: the cannot-drop / cannot-move notices for locked items.
 * - minecraft:keep_on_death: the notice that the item is kept after death.
 *
 * Native text without a dedicated hidden_components selector in this mod:
 * - Item name, including custom/variant names, and the optional inventory category line.
 * - Smithing template classification/description (SmithingTemplateItem).
 * - Disc fragment description (DiscFragmentItem; it is not a playable music disc).
 * - Other item/add-on descriptions supplied by native Item/ComponentItem handlers.
 * - The custom-properties notice (localization key item.customProperties).
 *
 * This catalogue concerns inventory/container item tooltips, not HUD action hints or menu help.
 * Other valid identifiers are preserved by normalize(), but do not suppress native lines.
 * Sources: the native handlers above and their item-specific appendFormattedHovertext overrides;
 * TooltipSectionPolicy defines the supported selectors; TooltipDisplayContext scopes their use
 * to tooltip generation. Inventory NBT and gameplay properties are never modified by filtering.
 */

/**
 * @brief Tooltip visibility control component `minecraft:tooltip_display`.
 *
 * @details Replaces the deprecated `show_in_tooltip` boolean parameter on individual components
 * (such as `enchantments`, `attribute_modifiers`). Provides centralized control over
 * whether the item's entire tooltip is hidden, or specific component sections are omitted.
 *
 * ### Supported parameters:
 * - `hide_tooltip` (bool, default `false`):
 *   If `true`, hides the entire hover tooltip for this item in inventories and containers.
 * - `hidden_components` (list<string>, default `[]`):
 *   List of component identifiers whose corresponding tooltip lines should be suppressed
 *   (e.g., `["minecraft:trim", "minecraft:lore"]`).
 *
 * ### Unsupported parameters:
 * - IDs without a corresponding Bedrock tooltip section (including arbitrary add-on descriptions):
 *   - **Status**: [Not supported] Preserved in NBT for round-trip compatibility; unknown IDs are ignored.
 *
 * ### Command examples:
 * @code
 * /give @s diamond_sword[tooltip_display={hide_tooltip:true}]
 * /give @s iron_chestplate[tooltip_display={hidden_components:["minecraft:trim","minecraft:lore"]}]
 * @endcode
 */
class TooltipDisplayComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "tooltip_display";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    MYCOMPANION_NDAPI static std::optional<TooltipDisplay> get(ItemStackBase const& stack);
};

} // namespace companion
