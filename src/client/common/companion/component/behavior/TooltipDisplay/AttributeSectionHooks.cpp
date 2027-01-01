#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"
#include "companion/component/behavior/TooltipDisplay/TooltipRuntime.h"

#include <ll/api/memory/Hook.h>
#include <mc/safety/RedactableString.h>
#include <mc/world/item/DiggerItem.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/TridentItem.h>
#include <mc/world/item/WeaponItem.h>
#include <mc/world/level/Level.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipDiggerItemHook,
    ll::memory::HookPriority::Normal,
    DiggerItem,
    &DiggerItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::Attributes)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipWeaponItemHook,
    ll::memory::HookPriority::Normal,
    WeaponItem,
    &WeaponItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::Attributes)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipTridentItemHook,
    ll::memory::HookPriority::Normal,
    TridentItem,
    &TridentItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::Attributes)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

std::span<SignatureHook const> attributeTooltipHooks() { return {}; }

} // namespace companion
