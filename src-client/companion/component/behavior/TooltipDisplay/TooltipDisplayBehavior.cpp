#include "companion/component/behavior/TooltipDisplay/TooltipDisplayBehavior.h"

#include "companion/component/types/TooltipDisplayComponent.h"

#include <mc/world/item/ItemStackBase.h>
#include <sstream>
#include <vector>

namespace companion {

namespace {

std::string filterHoverText(std::string const& text, ItemStackBase const& item, TooltipDisplay const& config) {
    if (config.hiddenComponents.empty() || text.empty()) {
        return text;
    }

    bool hideUnbreakable = false;
    bool hideLore        = false;

    for (auto const& comp : config.hiddenComponents) {
        std::string_view name = comp;
        if (name.starts_with("minecraft:")) {
            name.remove_prefix(10);
        }

        if (name == "unbreakable") {
            hideUnbreakable = true;
        } else if (name == "lore") {
            hideLore = true;
        }
    }

    auto const loreList = hideLore ? item.getCustomLore() : std::vector<std::string>{};

    std::istringstream stream(text);
    std::string        line;
    std::string        result;

    while (std::getline(stream, line)) {
        if (line.empty()) {
            continue;
        }

        if (hideUnbreakable && line.find("Unbreakable") != std::string::npos) {
            continue;
        }

        if (hideLore && !loreList.empty()) {
            bool isLoreLine = false;
            for (auto const& l : loreList) {
                if (line.find(l) != std::string::npos) {
                    isLoreLine = true;
                    break;
                }
            }

            if (isLoreLine) {
                continue;
            }
        }

        if (!result.empty()) {
            result += '\n';
        }
        result += line;
    }

    return result;
}

} // namespace

bool TooltipDisplayBehavior::hidesTooltip(ItemStackBase const& stack) {
    auto config = TooltipDisplayComponent::get(stack);
    return config && config->hideTooltip;
}

std::string TooltipDisplayBehavior::filterText(std::string const& text, ItemStackBase const& stack) {
    auto config = TooltipDisplayComponent::get(stack);
    return config ? filterHoverText(text, stack, *config) : text;
}

} // namespace companion
