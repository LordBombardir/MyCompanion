#include "companion/component/behavior/Consumable/ConsumableBehavior.h"
#include "companion/component/behavior/Instrument/InstrumentBehavior.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponBehavior.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemGetUseDurationComponentsHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::$getMaxUseDuration,
    int,
    ItemStack const* item
) {
    int const native = origin(item);

    if (!item || ConsumableBehavior::isReadingNativeDuration(*item)) return native;
    if (auto const duration = InstrumentBehavior::durationOverride(*this, *item)) return *duration;
    if (auto const duration = KineticWeaponBehavior::durationOverride(*item, native)) return *duration;

    return ConsumableBehavior::durationOverride(*item, native).value_or(native);
}

} // namespace companion
