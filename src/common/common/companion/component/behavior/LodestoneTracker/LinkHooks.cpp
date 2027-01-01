#include "companion/component/behavior/LodestoneTracker/LodestoneTrackerBehavior.h"
#include "companion/component/types/LodestoneTrackerComponent.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/LodestoneCompassItem.h>
#include <mc/world/level/BlockPos.h>
#include <mc/world/level/BlockSource.h>
#include <mc/world/level/Level.h>

namespace companion {

LL_AUTO_TYPE_STATIC_HOOK(
    LodestoneLinkTrackerHook,
    ll::memory::HookPriority::Normal,
    LodestoneCompassItem,
    &LodestoneCompassItem::linkCompassToLodestone,
    bool,
    ItemStack&   stack,
    BlockSource& region,
    BlockPos     position
) {
    bool const hasTracker = !region.getLevel().isClientSide() && LodestoneTrackerBehavior::isCompass(stack)
                         && LodestoneTrackerComponent::get(stack).has_value();
    bool const linked     = origin(stack, region, position);

    if (linked && hasTracker) LodestoneTrackerBehavior::onLinked(stack, region, position);
    return linked;
}

} // namespace companion
