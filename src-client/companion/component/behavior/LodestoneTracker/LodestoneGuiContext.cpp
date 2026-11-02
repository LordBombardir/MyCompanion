#include "companion/component/behavior/LodestoneTracker/LodestoneGuiContext.h"

#include "companion/component/behavior/LodestoneTracker/LodestoneCompassRuntime.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneGuiBindings.h"

#include <mc/client/gui/controls/renderers/InventoryItemRenderer.h>

namespace companion {

thread_local LodestoneGuiContext* LodestoneGuiContext::mCurrent = nullptr;

LodestoneGuiContext::LodestoneGuiContext(InventoryItemRenderer& renderer, PropertyBag const* bag)
: mItem(&renderer.mItemInstance.get()),
  mActive(isLodestoneCompassRuntimeEnabled()),
  mPrevious(mCurrent) {
    if (mActive) mTracker = LodestoneGuiBindings::read(bag);
    mCurrent = this;
}

LodestoneGuiContext::~LodestoneGuiContext() { mCurrent = mPrevious; }

bool LodestoneGuiContext::appliesTo(ItemStackBase const& item) {
    return mCurrent && mCurrent->mActive && mCurrent->mItem == &item;
}

std::optional<LodestoneTracker> LodestoneGuiContext::tracker(ItemStackBase const& item) {
    return appliesTo(item) ? mCurrent->mTracker : std::nullopt;
}

bool LodestoneGuiContext::restore() const { return mActive && LodestoneGuiBindings::restore(*mItem, mTracker); }

} // namespace companion
