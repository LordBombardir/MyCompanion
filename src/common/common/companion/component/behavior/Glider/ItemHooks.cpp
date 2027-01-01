#include "companion/component/behavior/Glider/GliderHooks.h"
#include "companion/component/types/GliderComponent.h"
#include "companion/component/types/MaxDamageComponent.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemInstance.h>

namespace companion {

LL_AUTO_TYPE_STATIC_HOOK(
    ItemIsFlyEnabledHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::isFlyEnabled,
    bool,
    ItemInstance const& item
) {
    if (origin(item)) {
        return true;
    }

    if (isGliderRuntimeEnabled() && !item.isNull() && item.mCount > 0 && item.mItem && GliderComponent::has(item)) {
        if (!item.isDamageableItem()) {
            return true;
        }

        short const maxDamage = static_cast<short>(MaxDamageComponent::get(item).value_or(item.mItem->getMaxDamage()));
        return item.getDamageValue() < maxDamage - 1;
    }

    return false;
}

} // namespace companion
