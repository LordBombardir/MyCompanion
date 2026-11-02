#pragma once

class ItemStackBase;

namespace Bedrock::Safety {
class RedactableString;
}

namespace companion {

class JukeboxTooltipBehavior final {
public:
    static void append(ItemStackBase const& stack, Bedrock::Safety::RedactableString& text);
};

} // namespace companion
