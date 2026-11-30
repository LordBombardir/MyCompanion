#include "companion/component/behavior/TooltipDisplay/TooltipDisplayBehavior.h"

#include "companion/component/behavior/JukeboxPlayable/JukeboxTooltipBehavior.h"
#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"
#include "companion/component/types/TooltipDisplayComponent.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <ll/api/memory/Signature.h>
#include <mc/deps/core/string/HashedString.h>
#include <mc/deps/nbt/CompoundTag.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemInstance.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/components/ComponentItem.h>
#include <mc/world/item/components/DyeableItemComponent.h>
#include <mc/world/item/components/RecordItemComponent.h>

namespace companion {

namespace {

void appendDyeTooltip(
    DyeableItemComponent const&        dye,
    ItemStackBase const&               stack,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    using namespace ll::memory_literals;
    using Append =
        void (*)(DyeableItemComponent const&, ItemStackBase const&, Bedrock::Safety::RedactableString&, bool);
    // TODO: Request MCAPI for DyeableItemComponent::appendFormattedHovertext.
    static auto const append = reinterpret_cast<Append>(
        "55 41 57 41 56 41 54 56 57 53 48 81 EC B0 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 28 FE FF FF FF 48 8B 4A 10"_sig
            .resolve()
    );
    if (append) append(dye, stack, text, showCategory);
}

void prepareDisplayStack(ItemStackBase& stack, TooltipSectionPolicy const& policy) {
    if (policy.hides(TooltipSection::CanBreak)) {
        stack.mCanDestroy.clear();
        stack.mCanDestroyHash = 0;
    }
    if (policy.hides(TooltipSection::CanPlaceOn)) {
        stack.mCanPlaceOn.clear();
        stack.mCanPlaceOnHash = 0;
    }

    if (!stack.mUserData) {
        return;
    }

    auto& tags = stack.mUserData->mTags;
    if (policy.hides(TooltipSection::Lore)) {
        auto const display = tags.find("display");
        if (display != tags.end() && display->second.is_object()) {
            display->second.get<CompoundTag>().mTags.erase("Lore");
        }
    }

    if (policy.hides(TooltipSection::DyedColor)) {
        tags.erase("customColor");
    }
    if (policy.hides(TooltipSection::ItemLock)) {
        tags.erase("minecraft:item_lock");
    }
    if (policy.hides(TooltipSection::KeepOnDeath)) {
        tags.erase("minecraft:keep_on_death");
    }
}

} // namespace

bool TooltipDisplayBehavior::hidesTooltip(ItemStackBase const& stack) {
    auto config = TooltipDisplayComponent::get(stack);
    return config && config->hideTooltip;
}

void TooltipDisplayBehavior::appendComponentText(
    ComponentItem const&               item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory,
    std::function<void()> const&       native
) {
    if (!TooltipDisplayContext::hides(stack, TooltipSection::Attributes)) {
        native();
        return;
    }

    // ComponentItem appends base information, dye, record, then attack damage.
    item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
    if (auto* dye = item.getComponent(HashedString("minecraft:dyeable"))) {
        appendDyeTooltip(*static_cast<DyeableItemComponent const*>(dye), stack, text, showCategory);
    }
    if (auto* record = item.getComponent(HashedString("minecraft:record"))) {
        JukeboxTooltipBehavior::appendRecordText(*static_cast<RecordItemComponent const*>(record), text);
    }
}

Bedrock::Safety::RedactableString TooltipDisplayBehavior::buildText(
    ItemStackBase const&                                      stack,
    Level&                                                    level,
    bool                                                      showCategory,
    std::function<Bedrock::Safety::RedactableString()> const& native
) {
    if (TooltipDisplayContext::isPrepared(stack)) {
        ActiveItemStackGuard guard(&stack);
        return native();
    }

    TooltipDisplayContext context(stack);
    if (context.policy().hidesTooltip()) {
        return Bedrock::Safety::RedactableString("");
    }

    if (context.policy().needsDisplayCopy()) {
        // The native copy constructor deep-copies user NBT and the permission vectors.
        // Only this short-lived display copy is edited, never inventory or shared item data.
        ItemInstance displayStack(stack);
        prepareDisplayStack(displayStack, context.policy());

        TooltipDisplayContext prepared(displayStack, context.policy(), true);
        return displayStack.getFormattedHovertext(level, showCategory);
    }

    ActiveItemStackGuard guard(&stack);
    return native();
}

} // namespace companion
