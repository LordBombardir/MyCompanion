#include "companion/component/behavior/Instrument/InstrumentTooltipBehavior.h"
#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"
#include "companion/component/behavior/TooltipDisplay/TooltipRuntime.h"

#include <ll/api/memory/Hook.h>
#include <mc/safety/RedactableString.h>
#include <mc/world/item/GoatHornItem.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/level/Level.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipGoatHornItemHook,
    ll::memory::HookPriority::Normal,
    GoatHornItem,
    &GoatHornItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::Instrument)
        || InstrumentTooltipBehavior::replacesNativeDescription(stack)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

std::span<SignatureHook const> instrumentTooltipHooks() { return {}; }

} // namespace companion
