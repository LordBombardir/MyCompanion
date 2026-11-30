#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"
#include "companion/component/behavior/TooltipDisplay/TooltipRuntime.h"

#include <array>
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

namespace {

void* sTrimTarget            = nullptr;
void* sFireworkTooltipTarget = nullptr;
void* sBucketTooltipTarget   = nullptr;

thread_local ItemStackBase const* sBaseTooltipStack = nullptr;

class BaseTooltipScope final {
public:
    explicit BaseTooltipScope(ItemStackBase const& stack) : mPrevious(sBaseTooltipStack) { sBaseTooltipStack = &stack; }

    ~BaseTooltipScope() { sBaseTooltipStack = mPrevious; }

    BaseTooltipScope(BaseTooltipScope const&)            = delete;
    BaseTooltipScope& operator=(BaseTooltipScope const&) = delete;

private:
    ItemStackBase const* mPrevious;
};

} // namespace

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
    BaseTooltipScope scope(stack);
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

LL_STATIC_HOOK(
    TooltipTrimHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sTrimTarget),
    void,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text
) {
    if (!TooltipDisplayContext::hides(stack, TooltipSection::Trim)) {
        origin(stack, level, text);
    }
}

LL_STATIC_HOOK(
    TooltipFireworkExplosionHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sFireworkTooltipTarget),
    void,
    CompoundTag const&                 explosion,
    Bedrock::Safety::RedactableString& text,
    std::string const&                 indent
) {
    if (!TooltipDisplayContext::hides(TooltipSection::FireworkExplosion)) {
        origin(explosion, text, indent);
    }
}

LL_STATIC_HOOK(
    TooltipSulfurCubeHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sBucketTooltipTarget),
    void,
    BucketItem const&                  item,
    ItemStackBase const&               stack,
    Level&                             level,
    Bedrock::Safety::RedactableString& text,
    bool                               showCategory
) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::SulfurCube)
        && item.mFillType == BucketFillType::SulfurCube) {
        item.Item::$appendFormattedHovertext(stack, level, text, showCategory);
        return;
    }

    origin(item, stack, level, text, showCategory);
}

std::span<SignatureHook const> sharedTooltipHooks() {
    using namespace ll::memory_literals;
    // TODO: Request MCAPI for the armor trim, firework charge and bucket tooltip formatters.
    static constexpr std::array kHooks{
        SignatureHook::bind<TooltipTrimHook>(
            "ArmorTrim::appendUpgradeHoverText",
            "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC E8 02 00 00 48 8D AC 24 80 00 00 00 48 C7 85 60 02 00 00 FE FF FF FF 4D 89 C4"_sig,
            sTrimTarget
        ),
        SignatureHook::bind<TooltipFireworkExplosionHook>(
            "FireworkChargeItem::getFormattedHoverText",
            "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 28 02 00 00 48 8D AC 24 80 00 00 00 48 C7 85 A0 01 00 00 FE FF FF FF 4D 89 C5"_sig,
            sFireworkTooltipTarget
        ),
        SignatureHook::bind<TooltipSulfurCubeHook>(
            "BucketItem::appendFormattedHovertext",
            "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 18 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 90 00 00 00 FE FF FF FF 4C 89 CE 48 89 D7"_sig,
            sBucketTooltipTarget
        ),
    };
    return kHooks;
}

} // namespace companion
