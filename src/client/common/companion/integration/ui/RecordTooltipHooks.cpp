#include "companion/component/behavior/JukeboxPlayable/JukeboxTooltipBehavior.h"
#include "companion/component/behavior/JukeboxPlayable/JukeboxTooltipContext.h"
#include "companion/component/behavior/TooltipDisplay/TooltipDisplayBehavior.h"
#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"
#include "companion/component/behavior/TooltipDisplay/TooltipRuntime.h"

#include <ll/api/memory/Hook.h>
#include <mc/safety/RedactableString.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/components/ComponentItem.h>
#include <mc/world/item/components/RecordItemComponent.h>
#include <mc/world/level/Level.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipComponentItemHook,
    ll::memory::HookPriority::Normal,
    ComponentItem,
    &ComponentItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    JukeboxTooltipContext context(&stack);
    TooltipDisplayBehavior::appendComponentText(*this, stack, level, text, showCategory, [&] {
        origin(stack, level, text, showCategory);
    });
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipRecordHook,
    ll::memory::HookPriority::Normal,
    RecordItemComponent,
    &RecordItemComponent::appendFormattedHovertext,
    void,
    Bedrock::Safety::RedactableString& text
) {
    if (TooltipDisplayContext::hides(TooltipSection::JukeboxPlayable)
        || JukeboxTooltipContext::replacesNativeDescription(*this)) {
        return;
    }

    origin(text);
}

void JukeboxTooltipBehavior::appendRecordText(
    RecordItemComponent const&         record,
    Bedrock::Safety::RedactableString& text
) {
    record.appendFormattedHovertext(text);
}

std::span<SignatureHook const> recordTooltipHooks() { return {}; }

} // namespace companion
