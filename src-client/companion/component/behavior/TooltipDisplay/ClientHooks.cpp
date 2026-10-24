#include "companion/component/types/TooltipDisplayComponent.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/gui/screens/models/ClientInstanceModel.h>
#include <mc/safety/RedactableString.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/level/Level.h>
#include <sstream>
#include <string>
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

LL_AUTO_TYPE_INSTANCE_HOOK(
    ClientInstanceModelGetFormattedHoverTextHook,
    ll::memory::HookPriority::Normal,
    ClientInstanceModel,
    &ClientInstanceModel::$getFormattedHoverText,
    std::string,
    ItemStackBase const& item,
    bool const           showCategory
) {
    if (auto const tooltip = TooltipDisplayComponent::get(item)) {
        if (tooltip->hideTooltip) {
            return "";
        }

        auto text = origin(item, showCategory);
        return filterHoverText(text, item, *tooltip);
    }

    return origin(item, showCategory);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseGetFormattedHovertextHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::getFormattedHovertext,
    Bedrock::Safety::RedactableString,
    Level& level,
    bool   showCategory
) {
    if (auto const tooltip = TooltipDisplayComponent::get(*this)) {
        if (tooltip->hideTooltip) {
            return Bedrock::Safety::RedactableString("");
        }
    }

    ActiveItemStackGuard const guard(this);
    return origin(level, showCategory);
}

} // namespace companion
