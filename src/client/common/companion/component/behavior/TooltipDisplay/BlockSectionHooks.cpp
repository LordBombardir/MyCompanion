#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"
#include "companion/component/behavior/TooltipDisplay/TooltipRuntime.h"

#include <ll/api/memory/Hook.h>
#include <mc/safety/RedactableString.h>
#include <mc/world/item/BannerItem.h>
#include <mc/world/item/DecoratedPotBlockItem.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/ShieldItem.h>
#include <mc/world/item/ShulkerBoxBlockItem.h>
#include <mc/world/level/Level.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipBannerItemHook,
    ll::memory::HookPriority::Normal,
    BannerItem,
    &BannerItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::BannerPatterns)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipShieldItemHook,
    ll::memory::HookPriority::Normal,
    ShieldItem,
    &ShieldItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::BannerPatterns)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipDecoratedPotBlockItemHook,
    ll::memory::HookPriority::Normal,
    DecoratedPotBlockItem,
    &DecoratedPotBlockItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::PotDecorations)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipShulkerBoxBlockItemHook,
    ll::memory::HookPriority::Normal,
    ShulkerBoxBlockItem,
    &ShulkerBoxBlockItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::Container)) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

std::span<SignatureHook const> blockTooltipHooks() { return {}; }

} // namespace companion
