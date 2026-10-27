#pragma once

#include <mc/safety/RedactableString.h>

#include <functional>

class ItemStackBase;
class Level;

namespace companion {

class TooltipDisplayBehavior final {
public:
    static bool hidesTooltip(ItemStackBase const& stack);

    static Bedrock::Safety::RedactableString buildText(
        ItemStackBase const&                                      stack,
        Level&                                                    level,
        bool                                                      showCategory,
        std::function<Bedrock::Safety::RedactableString()> const& native
    );
};

} // namespace companion
