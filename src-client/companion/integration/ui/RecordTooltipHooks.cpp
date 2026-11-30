#include "companion/component/behavior/JukeboxPlayable/JukeboxTooltipBehavior.h"
#include "companion/component/behavior/JukeboxPlayable/JukeboxTooltipContext.h"
#include "companion/component/behavior/TooltipDisplay/TooltipDisplayBehavior.h"
#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"
#include "companion/component/behavior/TooltipDisplay/TooltipRuntime.h"

#include <array>
#include <ll/api/memory/Hook.h>
#include <mc/safety/RedactableString.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/components/ComponentItem.h>
#include <mc/world/item/components/RecordItemComponent.h>
#include <mc/world/level/Level.h>

namespace companion {

namespace {
void* sRecordTooltipTarget = nullptr;
}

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

LL_STATIC_HOOK(
    TooltipRecordHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sRecordTooltipTarget),
    void,
    RecordItemComponent const&         record,
    Bedrock::Safety::RedactableString& text
) {
    if (TooltipDisplayContext::hides(TooltipSection::JukeboxPlayable)
        || JukeboxTooltipContext::replacesNativeDescription(record)) {
        return;
    }

    origin(record, text);
}

void JukeboxTooltipBehavior::appendRecordText(
    RecordItemComponent const&         record,
    Bedrock::Safety::RedactableString& text
) {
    using Append = void (*)(RecordItemComponent const&, Bedrock::Safety::RedactableString&);
    if (auto const append = reinterpret_cast<Append>(sRecordTooltipTarget)) append(record, text);
}

std::span<SignatureHook const> recordTooltipHooks() {
    using namespace ll::memory_literals;
    // TODO: Request MCAPI for RecordItemComponent::appendFormattedHovertext.
    static constexpr std::array kHooks{SignatureHook::bind<TooltipRecordHook>(
        "RecordItemComponent::appendFormattedHovertext",
        "55 56 57 53 48 81 EC B8 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 30 FE FF FF FF 48 89 D6 48 8D 7D B0"_sig,
        sRecordTooltipTarget
    )};
    return kHooks;
}

} // namespace companion
