#pragma once

#include <string>

class ItemStackBase;

namespace companion {

class TooltipDisplayBehavior final {
public:
    static bool hidesTooltip(ItemStackBase const& stack);

    static std::string filterText(std::string const& text, ItemStackBase const& stack);
};

} // namespace companion
