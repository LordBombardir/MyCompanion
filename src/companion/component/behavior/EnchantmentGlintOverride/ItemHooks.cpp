#include "companion/component/types/EnchantmentGlintOverrideComponent.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemIsGlintHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$isGlint,
    bool,
    ItemStackBase const& stack
) {
    if (auto const glint = EnchantmentGlintOverrideComponent::get(stack)) {
        return *glint;
    }

    return origin(stack);
}

} // namespace companion
