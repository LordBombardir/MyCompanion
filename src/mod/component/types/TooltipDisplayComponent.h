#pragma once

#include "mod/component/ItemComponent.h"

#include <string>
#include <vector>

namespace companion {

struct TooltipDisplay {
    bool                     hideTooltip = false;
    std::vector<std::string> hiddenComponents; // component ids as written by the user
};

// minecraft:tooltip_display={hide_tooltip:<bool>, hidden_components:[<id>...]}
class TooltipDisplayComponent final : public ItemComponent {
public:
    static constexpr std::string_view kId = "tooltip_display";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    [[nodiscard]] static std::optional<TooltipDisplay> get(ItemStackBase const& stack);
};

} // namespace companion
