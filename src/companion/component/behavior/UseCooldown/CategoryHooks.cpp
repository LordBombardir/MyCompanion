#include "companion/component/behavior/UseCooldown/UseCooldownContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/EnderpearlItem.h>
#include <mc/world/item/GoatHornItem.h>
#include <mc/world/item/IceBombItem.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ShieldItem.h>
#include <mc/world/item/components/ComponentItem.h>

namespace companion {

// The use/render scope owns the per-stack category for the whole native operation.

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemCustomCooldownCategoryHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$getCooldownCategory,
    HashedString const&
) {
    if (auto const* context = UseCooldownContext::find(this)) {
        return context->getCooldown().getCategory();
    }

    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentItemCustomCooldownCategoryHook,
    ll::memory::HookPriority::Normal,
    ComponentItem,
    &ComponentItem::$getCooldownCategory,
    HashedString const&
) {
    if (auto const* context = UseCooldownContext::find(this)) {
        return context->getCooldown().getCategory();
    }

    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    EnderpearlItemCustomCooldownCategoryHook,
    ll::memory::HookPriority::Normal,
    EnderpearlItem,
    &EnderpearlItem::$getCooldownCategory,
    HashedString const&
) {
    if (auto const* context = UseCooldownContext::find(this)) {
        return context->getCooldown().getCategory();
    }

    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    GoatHornItemCustomCooldownCategoryHook,
    ll::memory::HookPriority::Normal,
    GoatHornItem,
    &GoatHornItem::$getCooldownCategory,
    HashedString const&
) {
    if (auto const* context = UseCooldownContext::find(this)) {
        return context->getCooldown().getCategory();
    }

    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    IceBombItemCustomCooldownCategoryHook,
    ll::memory::HookPriority::Normal,
    IceBombItem,
    &IceBombItem::$getCooldownCategory,
    HashedString const&
) {
    if (auto const* context = UseCooldownContext::find(this)) {
        return context->getCooldown().getCategory();
    }

    return origin();
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ShieldItemCustomCooldownCategoryHook,
    ll::memory::HookPriority::Normal,
    ShieldItem,
    &ShieldItem::$getCooldownCategory,
    HashedString const&
) {
    if (auto const* context = UseCooldownContext::find(this)) {
        return context->getCooldown().getCategory();
    }

    return origin();
}

} // namespace companion
