#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace companion {

enum class TooltipSection : std::uint8_t {
    Lore,
    Enchantments,
    StoredEnchantments,
    Attributes,
    Trim,
    DyedColor,
    PotionContents,
    StewEffects,
    OminousBottle,
    FireworkExplosion,
    Fireworks,
    JukeboxPlayable,
    Instrument,
    WrittenBook,
    BannerPatterns,
    PotDecorations,
    Map,
    Container,
    BundleContents,
    SulfurCube,
    CanBreak,
    CanPlaceOn,
    ItemLock,
    KeepOnDeath,
};

class TooltipSectionPolicy final {
public:
    TooltipSectionPolicy() = default;
    TooltipSectionPolicy(bool hideTooltip, std::vector<std::string> const& hiddenComponents);

    [[nodiscard]] bool hidesTooltip() const { return mHideTooltip; }
    [[nodiscard]] bool hides(TooltipSection section) const;
    [[nodiscard]] bool needsDisplayCopy() const;

private:
    bool          mHideTooltip    = false;
    std::uint32_t mHiddenSections = 0;
};

} // namespace companion
