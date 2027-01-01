#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"
#include "companion/component/behavior/TooltipDisplay/TooltipRuntime.h"

#include <ll/api/memory/Hook.h>
#include <mc/deps/nbt/CompoundTag.h>
#include <mc/safety/RedactableString.h>
#include <mc/world/item/BucketFillType.h>
#include <mc/world/item/BucketItem.h>
#include <mc/world/item/FireworkChargeItem.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/enchanting/ItemEnchants.h>
#include <mc/world/item/registry/ArmorTrim.h>
#include <mc/world/level/Level.h>

namespace companion {

static thread_local ItemStackBase const* sBaseTooltipStack = nullptr;

class TooltipBaseItemScope final {
public:
    explicit TooltipBaseItemScope(ItemStackBase const& stack) : mPrevious(sBaseTooltipStack) {
        sBaseTooltipStack = &stack;
    }

    ~TooltipBaseItemScope() { sBaseTooltipStack = mPrevious; }

    TooltipBaseItemScope(TooltipBaseItemScope const&)            = delete;
    TooltipBaseItemScope& operator=(TooltipBaseItemScope const&) = delete;

private:
    ItemStackBase const* mPrevious;
};

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipBaseItemHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    TooltipBaseItemScope scope(stack);
    origin(stack, level, text, showCategory);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipEnchantmentsHook,
    ll::memory::HookPriority::Normal,
    ItemEnchants,
    &ItemEnchants::getAllEnchants,
    std::vector<EnchantmentInstance>
) {
    // Item::appendFormattedHovertext indexes getEnchantNames() by getAllEnchants().size().
    // Suppress the loop, not just its names. Outside this base formatter, damage and
    // efficiency calculations must continue to see every enchantment.
    if (sBaseTooltipStack && TooltipDisplayContext::hidesEnchantments(*sBaseTooltipStack)) {
        return {};
    }

    return origin();
}

LL_AUTO_TYPE_STATIC_HOOK(
    TooltipTrimHook,
    ll::memory::HookPriority::Normal,
    ArmorTrim,
    &ArmorTrim::appendUpgradeHoverText,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text
) {
    if (!TooltipDisplayContext::hides(stack, TooltipSection::Trim)) {
        origin(stack, level, text);
    }
}

LL_AUTO_TYPE_STATIC_HOOK(
    TooltipFireworkExplosionHook,
    ll::memory::HookPriority::Normal,
    FireworkChargeItem,
    &FireworkChargeItem::getFormattedHoverText,
    void,
    CompoundTag const&                 explosion,
    Bedrock::Safety::RedactableString& text,
    std::string const&                 indent
) {
    if (!TooltipDisplayContext::hides(TooltipSection::FireworkExplosion)) {
        origin(explosion, text, indent);
    }
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    TooltipSulfurCubeHook,
    ll::memory::HookPriority::Normal,
    BucketItem,
    &BucketItem::$appendFormattedHovertext,
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::SulfurCube) && mFillType == BucketFillType::SulfurCube) {
        Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(stack, level, text, showCategory);
}

std::span<SignatureHook const> sharedTooltipHooks() { return {}; }

} // namespace companion
