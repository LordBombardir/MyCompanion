#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"

#include "companion/component/types/TooltipDisplayComponent.h"

#include <mc/world/item/ItemStackBase.h>

namespace companion {

namespace {

thread_local TooltipDisplayContext const* sContext = nullptr;

TooltipSectionPolicy policyFor(ItemStackBase const& stack) {
    auto config = TooltipDisplayComponent::get(stack);
    return config ? TooltipSectionPolicy(config->hideTooltip, config->hiddenComponents) : TooltipSectionPolicy{};
}

} // namespace

TooltipDisplayContext::TooltipDisplayContext(ItemStackBase const& stack)
: TooltipDisplayContext(stack, policyFor(stack), false) {}

TooltipDisplayContext::TooltipDisplayContext(ItemStackBase const& stack, TooltipSectionPolicy policy, bool prepared)
: mStack(&stack),
  mPolicy(policy),
  mPrepared(prepared),
  mPrevious(sContext) {
    sContext = this;
}

TooltipDisplayContext::~TooltipDisplayContext() { sContext = mPrevious; }

bool TooltipDisplayContext::hides(TooltipSection section) { return sContext && sContext->mPolicy.hides(section); }

bool TooltipDisplayContext::hides(ItemStackBase const& stack, TooltipSection section) {
    return sContext && sContext->mStack == &stack && sContext->mPolicy.hides(section);
}

bool TooltipDisplayContext::hidesEnchantments(ItemStackBase const& stack) {
    if (!sContext || sContext->mStack != &stack) {
        return false;
    }

    auto const type = stack.getTypeName();

    bool const book = type == "minecraft:enchanted_book" || type == "enchanted_book";
    return sContext->mPolicy.hides(book ? TooltipSection::StoredEnchantments : TooltipSection::Enchantments);
}

bool TooltipDisplayContext::isPrepared(ItemStackBase const& stack) {
    return sContext && sContext->mStack == &stack && sContext->mPrepared;
}

} // namespace companion
