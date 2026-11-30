#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"
#include "companion/component/behavior/TooltipDisplay/TooltipRuntime.h"

#include <array>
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

namespace {
void* sBannerTarget       = nullptr;
void* sShieldTarget       = nullptr;
void* sDecoratedPotTarget = nullptr;
} // namespace

LL_STATIC_HOOK(
    TooltipBannerItemHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sBannerTarget),
    void,
    BannerItem const&                  item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::BannerPatterns)) {
        item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(item, stack, level, text, showCategory);
}

LL_STATIC_HOOK(
    TooltipShieldItemHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sShieldTarget),
    void,
    ShieldItem const&                  item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::BannerPatterns)) {
        item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(item, stack, level, text, showCategory);
}

LL_STATIC_HOOK(
    TooltipDecoratedPotBlockItemHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sDecoratedPotTarget),
    void,
    DecoratedPotBlockItem const&       item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::PotDecorations)) {
        item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(item, stack, level, text, showCategory);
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

std::span<SignatureHook const> blockTooltipHooks() {
    using namespace ll::memory_literals;
    // TODO: Request MCAPI for the banner, shield and decorated-pot tooltip formatters.
    static constexpr std::array kHooks{
        SignatureHook::bind<TooltipBannerItemHook>(
            "BannerItem::appendFormattedHovertext",
            "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 48 01 00 00 48 8D AC 24 80 00 00 00 0F 29 B5 B0 00 00 00 48 C7 85 A8 00 00 00 FE FF FF FF 4D 89 CF 48 89 D7"_sig,
            sBannerTarget
        ),
        SignatureHook::bind<TooltipShieldItemHook>(
            "ShieldItem::appendFormattedHovertext",
            "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 78 01 00 00 48 8D AC 24 80 00 00 00 0F 29 B5 E0 00 00 00 48 C7 85 D8 00 00 00 FE FF FF FF 4D 89 CF 48 89 D6"_sig,
            sShieldTarget
        ),
        SignatureHook::bind<TooltipDecoratedPotBlockItemHook>(
            "DecoratedPotBlockItem::appendFormattedHovertext",
            "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 88 02 00 00 48 8D AC 24 80 00 00 00 0F 29 B5 F0 01 00 00 48 C7 85 E8 01 00 00 FE FF FF FF 4D 89 CD"_sig,
            sDecoratedPotTarget
        ),
    };
    return kHooks;
}

} // namespace companion
