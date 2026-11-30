#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"
#include "companion/component/behavior/TooltipDisplay/TooltipRuntime.h"

#include <array>
#include <ll/api/memory/Hook.h>
#include <mc/safety/RedactableString.h>
#include <mc/world/item/DiggerItem.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/TridentItem.h>
#include <mc/world/item/WeaponItem.h>
#include <mc/world/level/Level.h>

namespace companion {

namespace {
void* sDiggerTarget  = nullptr;
void* sWeaponTarget  = nullptr;
void* sTridentTarget = nullptr;
} // namespace

LL_STATIC_HOOK(
    TooltipDiggerItemHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sDiggerTarget),
    void,
    DiggerItem const&                  item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::Attributes)) {
        item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(item, stack, level, text, showCategory);
}

LL_STATIC_HOOK(
    TooltipWeaponItemHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sWeaponTarget),
    void,
    WeaponItem const&                  item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::Attributes)) {
        item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(item, stack, level, text, showCategory);
}

LL_STATIC_HOOK(
    TooltipTridentItemHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sTridentTarget),
    void,
    TridentItem const&                 item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::Attributes)) {
        item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(item, stack, level, text, showCategory);
}

std::span<SignatureHook const> attributeTooltipHooks() {
    using namespace ll::memory_literals;
    // TODO: Request MCAPI for the attribute-bearing item tooltip formatters.
    static constexpr std::array kHooks{
        SignatureHook::bind<TooltipDiggerItemHook>(
            "DiggerItem::appendFormattedHovertext",
            "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 38 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 B0 00 00 00 FE FF FF FF 4C 89 CE 48 89 D7 48 89 CB 0F B6 85 20 01 00 00 88 44 24 20 E8 ?? ?? ?? ?? 48 8B 03"_sig,
            sDiggerTarget
        ),
        SignatureHook::bind<TooltipWeaponItemHook>(
            "WeaponItem::appendFormattedHovertext",
            "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 38 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 B0 00 00 00 FE FF FF FF 4C 89 CE 48 89 D7 48 89 CB 0F B6 85 20 01 00 00 88 44 24 20 E8 B1"_sig,
            sWeaponTarget
        ),
        SignatureHook::bind<TooltipTridentItemHook>(
            "TridentItem::appendFormattedHovertext",
            "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 38 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 B0 00 00 00 FE FF FF FF 4C 89 CE 48 89 D7 48 89 CB 0F B6 85 20 01 00 00 88 44 24 20 E8 E1"_sig,
            sTridentTarget
        ),
    };
    return kHooks;
}

} // namespace companion
