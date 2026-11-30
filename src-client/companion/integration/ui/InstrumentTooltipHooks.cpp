#include "companion/component/behavior/Instrument/InstrumentTooltipBehavior.h"
#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"
#include "companion/component/behavior/TooltipDisplay/TooltipRuntime.h"

#include <array>
#include <ll/api/memory/Hook.h>
#include <mc/safety/RedactableString.h>
#include <mc/world/item/GoatHornItem.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/level/Level.h>

namespace companion {

namespace {
void* sGoatHornTooltipTarget = nullptr;
}

LL_STATIC_HOOK(
    TooltipGoatHornItemHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sGoatHornTooltipTarget),
    void,
    GoatHornItem const&                item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::Instrument)
        || InstrumentTooltipBehavior::replacesNativeDescription(stack)) {
        item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(item, stack, level, text, showCategory);
}

std::span<SignatureHook const> instrumentTooltipHooks() {
    using namespace ll::memory_literals;
    // TODO: Request MCAPI for GoatHornItem::appendFormattedHovertext.
    static constexpr std::array kHooks{SignatureHook::bind<TooltipGoatHornItemHook>(
        "GoatHornItem::appendFormattedHovertext",
        "55 41 57 41 56 41 54 56 57 53 48 81 EC 10 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 88 00 00 00 FE FF FF FF 4C 89 CE 48 89 D7"_sig,
        sGoatHornTooltipTarget
    )};
    return kHooks;
}

} // namespace companion
