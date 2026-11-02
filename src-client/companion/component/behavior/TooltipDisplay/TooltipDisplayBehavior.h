#pragma once

#include <mc/safety/RedactableString.h>

#include <functional>

class ItemStackBase;
class ComponentItem;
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

    static void appendComponentText(
        ComponentItem const&               item,
        ItemStackBase const&               stack,
        Level&                             level,
        Bedrock::Safety::RedactableString& text,
        bool                               showCategory,
        std::function<void()> const&       native
    );
};

} // namespace companion
