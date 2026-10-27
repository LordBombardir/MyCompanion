#include "companion/component/behavior/TooltipDisplay/TooltipSection.h"

namespace companion {

namespace {

constexpr std::array<std::string_view, 24> kSelectors = {
    "lore",
    "enchantments",
    "stored_enchantments",
    "attribute_modifiers",
    "trim",
    "dyed_color",
    "potion_contents",
    "suspicious_stew_effects",
    "ominous_bottle_amplifier",
    "firework_explosion",
    "fireworks",
    "jukebox_playable",
    "instrument",
    "written_book_content",
    "banner_patterns",
    "pot_decorations",
    "map_id",
    "container",
    "bundle_contents",
    "sulfur_cube_content",
    "can_break",
    "can_place_on",
    "item_lock",
    "keep_on_death",
};

constexpr std::uint32_t bit(TooltipSection section) { return std::uint32_t{1} << static_cast<unsigned>(section); }

} // namespace

TooltipSectionPolicy::TooltipSectionPolicy(bool hideTooltip, std::vector<std::string> const& hiddenComponents)
: mHideTooltip(hideTooltip) {
    for (std::string_view id : hiddenComponents) {
        if (id.starts_with("minecraft:")) {
            id.remove_prefix(10);
        }

        for (std::size_t index = 0; index < kSelectors.size(); ++index) {
            if (id == kSelectors[index]) {
                mHiddenSections |= bit(static_cast<TooltipSection>(index));
                break;
            }
        }
    }
}

bool TooltipSectionPolicy::hides(TooltipSection section) const {
    return mHideTooltip || (mHiddenSections & bit(section)) != 0;
}

bool TooltipSectionPolicy::needsDisplayCopy() const {
    constexpr auto kCopySections = bit(TooltipSection::Lore) | bit(TooltipSection::DyedColor)
                                 | bit(TooltipSection::CanBreak) | bit(TooltipSection::CanPlaceOn)
                                 | bit(TooltipSection::ItemLock) | bit(TooltipSection::KeepOnDeath);

    return (mHiddenSections & kCopySections) != 0;
}

} // namespace companion
