#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/safety/RedactableString.h>
#include <mc/world/item/ArrowItem.h>
#include <mc/world/item/FireworksItem.h>
#include <mc/world/item/GoatHornItem.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/LingeringPotionItem.h>
#include <mc/world/item/MapItem.h>
#include <mc/world/item/OminousBottleItem.h>
#include <mc/world/item/PotionItem.h>
#include <mc/world/item/SplashPotionItem.h>
#include <mc/world/item/SuspiciousStewItem.h>
#include <mc/world/item/WrittenBookItem.h>
#include <mc/world/level/Level.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipArrowItemHook,
    ll::memory::HookPriority::Normal,
    ArrowItem,
    &ArrowItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::PotionContents)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipPotionItemHook,
    ll::memory::HookPriority::Normal,
    PotionItem,
    &PotionItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::PotionContents)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipSplashPotionItemHook,
    ll::memory::HookPriority::Normal,
    SplashPotionItem,
    &SplashPotionItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::PotionContents)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipLingeringPotionItemHook,
    ll::memory::HookPriority::Normal,
    LingeringPotionItem,
    &LingeringPotionItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::PotionContents)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipSuspiciousStewItemHook,
    ll::memory::HookPriority::Normal,
    SuspiciousStewItem,
    &SuspiciousStewItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::StewEffects)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipOminousBottleItemHook,
    ll::memory::HookPriority::Normal,
    OminousBottleItem,
    &OminousBottleItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::OminousBottle)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipFireworksItemHook,
    ll::memory::HookPriority::Normal,
    FireworksItem,
    &FireworksItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::Fireworks)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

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
    if (TooltipDisplayContext::hides(stack, TooltipSection::Instrument)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipWrittenBookItemHook,
    ll::memory::HookPriority::Normal,
    WrittenBookItem,
    &WrittenBookItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::WrittenBook)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipMapItemHook,
    ll::memory::HookPriority::Normal,
    MapItem,
    &MapItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::Map)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

} // namespace companion
