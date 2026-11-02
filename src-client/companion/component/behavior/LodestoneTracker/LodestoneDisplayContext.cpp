#include "companion/component/behavior/LodestoneTracker/LodestoneDisplayContext.h"

#include "companion/component/behavior/LodestoneTracker/LodestoneCompassFrames.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneCompassRuntime.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneTrackerBehavior.h"
#include "companion/component/types/LodestoneTrackerComponent.h"

#include <mc/world/actor/item/ItemActor.h>

namespace companion {

thread_local LodestoneDisplayContext* LodestoneDisplayContext::mCurrent = nullptr;

LodestoneDisplayContext::LodestoneDisplayContext(
    ItemStackBase const& item,
    BlockSource const&   region,
    BlockPos const&      position,
    std::uint8_t         facing
)
: mItem(&item),
  mPrevious(mCurrent) {
    if (isLodestoneCompassRuntimeEnabled() && LodestoneTrackerBehavior::isCompass(item)) {
        if (auto tracker = LodestoneTrackerComponent::get(item))
            mFrame = lodestoneCompassFrames().displayFrame(region, position, facing, *tracker);
    }

    // An unrelated nested item forms a barrier, rather than borrowing the outer
    // compass's frame. Scopes hold only stack-local pointers while native renders.
    mCurrent = this;
}

LodestoneDisplayContext::~LodestoneDisplayContext() { mCurrent = mPrevious; }

LodestoneDisplayContext::LodestoneDisplayContext(ItemActor& actor, float frameAlpha)
: mItem(&actor.item()),
  mPrevious(mCurrent) {
    if (isLodestoneCompassRuntimeEnabled() && LodestoneTrackerBehavior::isCompass(*mItem)) {
        if (auto tracker = LodestoneTrackerComponent::get(*mItem)) {
            mFrame = lodestoneCompassFrames().droppedFrame(actor, *tracker, frameAlpha);
        }
    }

    mCurrent = this;
}

std::optional<int> LodestoneDisplayContext::frame(ItemStackBase const& item) {
    return mCurrent && mCurrent->mItem == &item ? mCurrent->mFrame : std::nullopt;
}

} // namespace companion
