#include "companion/component/behavior/LodestoneTracker/LodestoneTrackerBehavior.h"

#include "companion/component/behavior/LodestoneTracker/LodestoneTargetResolver.h"
#include "companion/component/types/LodestoneTrackerComponent.h"

#include <mc/world/item/ItemStack.h>
#include <mc/world/level/BlockPos.h>
#include <mc/world/level/BlockSource.h>
#include <mc/world/level/Level.h>

namespace companion {

void LodestoneTrackerBehavior::onLinked(ItemStack& stack, BlockSource& region, BlockPos const& position) {
    auto& level = region.getLevel();
    if (level.isClientSide() || !isCompass(stack)) return;

    LodestoneTrackerComponent const component;

    auto name = LodestoneTargetResolver::dimensionIdentifier(level, region.getDimensionId());
    if (!name) {
        // Let the successfully linked native compass handle an identifier that
        // cannot be represented by the component's resource-identifier schema.
        component.remove(stack);
        return;
    }

    LodestoneTracker tracker;
    tracker.mTarget = LodestoneTracker::Target{
        {position.x, position.y, position.z},
        std::move(*name)
    };

    component.apply(stack, tracker.toNbt());
}

} // namespace companion
