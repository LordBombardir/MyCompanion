#pragma once

class ItemStackBase;
class RecordItemComponent;

namespace Bedrock::Safety {
class RedactableString;
}

namespace companion {

class JukeboxTooltipBehavior final {
public:
    static void append(ItemStackBase const& stack, Bedrock::Safety::RedactableString& text);
    static void appendRecordText(RecordItemComponent const& record, Bedrock::Safety::RedactableString& text);
};

} // namespace companion
