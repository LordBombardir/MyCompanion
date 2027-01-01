#include "companion/component/behavior/JukeboxPlayable/JukeboxTooltipBehavior.h"

#include "companion/component/behavior/JukeboxPlayable/JukeboxPlayableBehavior.h"
#include "companion/component/behavior/JukeboxPlayable/JukeboxTooltipContext.h"
#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"
#include "companion/component/types/JukeboxPlayableComponent.h"

#include <mc/world/item/components/RecordItemComponent.h>

namespace companion {

void JukeboxTooltipBehavior::append(ItemStackBase const& stack, Bedrock::Safety::RedactableString& text) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::JukeboxPlayable) || !JukeboxPlayableComponent::get(stack)) {
        return;
    }

    if (auto const* record = JukeboxPlayableBehavior::recordForTooltip(stack)) {
        // A nested tooltip may still have its parent's formatter context. Our own
        // canonical record line must not be mistaken for that parent's native line.
        JukeboxTooltipContext barrier(nullptr);
        appendRecordText(*record, text);
    }
}

} // namespace companion
