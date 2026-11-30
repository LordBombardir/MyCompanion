#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"
#include "companion/component/behavior/TooltipDisplay/TooltipRuntime.h"

#include <array>
#include <ll/api/memory/Hook.h>
#include <mc/safety/RedactableString.h>
#include <mc/world/item/ArrowItem.h>
#include <mc/world/item/FireworksItem.h>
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

namespace {
void* sArrowTarget           = nullptr;
void* sSplashPotionTarget    = nullptr;
void* sLingeringPotionTarget = nullptr;
void* sSuspiciousStewTarget  = nullptr;
void* sOminousBottleTarget   = nullptr;
void* sFireworksTarget       = nullptr;
void* sWrittenBookTarget     = nullptr;
void* sMapTarget             = nullptr;
} // namespace

LL_STATIC_HOOK(
    TooltipArrowItemHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sArrowTarget),
    void,
    ArrowItem const&                   item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::PotionContents)) {
        item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(item, stack, level, text, showCategory);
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

LL_STATIC_HOOK(
    TooltipSplashPotionItemHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSplashPotionTarget),
    void,
    SplashPotionItem const&            item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::PotionContents)) {
        item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(item, stack, level, text, showCategory);
}

LL_STATIC_HOOK(
    TooltipLingeringPotionItemHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sLingeringPotionTarget),
    void,
    LingeringPotionItem const&         item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::PotionContents)) {
        item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(item, stack, level, text, showCategory);
}

LL_STATIC_HOOK(
    TooltipSuspiciousStewItemHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSuspiciousStewTarget),
    void,
    SuspiciousStewItem const&          item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::StewEffects)) {
        item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(item, stack, level, text, showCategory);
}

LL_STATIC_HOOK(
    TooltipOminousBottleItemHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sOminousBottleTarget),
    void,
    OminousBottleItem const&           item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::OminousBottle)) {
        item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(item, stack, level, text, showCategory);
}

LL_STATIC_HOOK(
    TooltipFireworksItemHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sFireworksTarget),
    void,
    FireworksItem const&               item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::Fireworks)) {
        item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(item, stack, level, text, showCategory);
}

LL_STATIC_HOOK(
    TooltipWrittenBookItemHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sWrittenBookTarget),
    void,
    WrittenBookItem const&             item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::WrittenBook)) {
        item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(item, stack, level, text, showCategory);
}

LL_STATIC_HOOK(
    TooltipMapItemHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sMapTarget),
    void,
    MapItem const&                     item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::Map)) {
        item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(item, stack, level, text, showCategory);
}

std::span<SignatureHook const> itemTooltipHooks() {
    using namespace ll::memory_literals;
    // TODO: Request MCAPI for these item-specific tooltip formatters.
    static constexpr std::array kHooks{
        SignatureHook::bind<TooltipArrowItemHook>(
            "ArrowItem::appendFormattedHovertext",
            "55 56 57 53 48 83 EC 48 48 8D 6C 24 40 48 C7 45 00 FE FF FF FF 4C 89 CE 4C 89 C7 48 89 D3 0F B6 45 50"_sig,
            sArrowTarget
        ),
        SignatureHook::bind<TooltipSplashPotionItemHook>(
            "SplashPotionItem::appendFormattedHovertext",
            "55 56 57 53 48 83 EC 48 48 8D 6C 24 40 48 C7 45 00 FE FF FF FF 4C 89 CE 4C 89 C3 48 89 D7 0F B6 45 50 88 44 24 20 E8 25"_sig,
            sSplashPotionTarget
        ),
        SignatureHook::bind<TooltipLingeringPotionItemHook>(
            "LingeringPotionItem::appendFormattedHovertext",
            "55 56 57 53 48 83 EC 48 48 8D 6C 24 40 48 C7 45 00 FE FF FF FF 4C 89 CE 4C 89 C3 48 89 D7 0F B6 45 50 88 44 24 20 E8 95"_sig,
            sLingeringPotionTarget
        ),
        SignatureHook::bind<TooltipSuspiciousStewItemHook>(
            "SuspiciousStewItem::appendFormattedHovertext",
            "55 41 57 41 56 56 57 53 48 81 EC E8 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 60 FE FF FF FF 4C 89 CE 4C 89 C7 48 89 D3 0F B6 85 C0 00 00 00"_sig,
            sSuspiciousStewTarget
        ),
        SignatureHook::bind<TooltipOminousBottleItemHook>(
            "OminousBottleItem::appendFormattedHovertext",
            "55 56 57 53 48 81 EC 98 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 10 01 00 00 FE FF FF FF 4C 89 CE"_sig,
            sOminousBottleTarget
        ),
        SignatureHook::bind<TooltipFireworksItemHook>(
            "FireworksItem::appendFormattedHovertext",
            "55 41 57 41 56 41 54 56 57 53 48 81 EC 50 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 C8 00 00 00 FE FF FF FF 4C 89 CE"_sig,
            sFireworksTarget
        ),
        SignatureHook::bind<TooltipWrittenBookItemHook>(
            "WrittenBookItem::appendFormattedHovertext",
            "55 41 57 41 56 41 54 56 57 53 48 81 EC 30 01 00 00 48 8D AC 24 80 00 00 00 0F 29 B5 A0 00 00 00 48 C7 85 98 00 00 00 FE FF FF FF 4C 89 CE"_sig,
            sWrittenBookTarget
        ),
        SignatureHook::bind<TooltipMapItemHook>(
            "MapItem::appendFormattedHovertext",
            "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC B8 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 30 01 00 00 FE FF FF FF 4C 89 CE"_sig,
            sMapTarget
        ),
    };
    return kHooks;
}

} // namespace companion
