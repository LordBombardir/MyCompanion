#pragma once

class ItemStackBase;

namespace Bedrock::Safety {
class RedactableString;
}

namespace companion {

class InstrumentTooltipBehavior final {
public:
    [[nodiscard]] static bool replacesNativeDescription(ItemStackBase const& stack);

    static void append(ItemStackBase const& stack, Bedrock::Safety::RedactableString& text);
};

} // namespace companion
