#include "companion/component/behavior/CustomModelData/CustomModelDataRenderContext.h"

#include "companion/component/types/CustomModelDataComponent.h"

#include <mc/world/actor/RenderParams.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

thread_local CustomModelDataRenderContext* CustomModelDataRenderContext::mCurrent = nullptr;

CustomModelDataRenderContext::CustomModelDataRenderContext(Actor const& actor, ItemStackBase const& item)
: mActor(actor),
  mItem(item),
  mPrevious(mCurrent) {
    mCurrent = this;
}

CustomModelDataRenderContext::~CustomModelDataRenderContext() { mCurrent = mPrevious; }

ItemStackBase const* CustomModelDataRenderContext::item(RenderParams const& params) {
    // The nearest render is a barrier, including a render without this component.
    // Never borrow the main hand for an offhand, armor or nested actor render.
    if (mCurrent && params.mActor == &mCurrent->mActor) return &mCurrent->mItem;
    return params.mItemStackBasePtr;
}

std::shared_ptr<CustomModelData const> CustomModelDataRenderContext::snapshot(RenderParams const& params) {
    auto* scope = mCurrent && params.mActor == &mCurrent->mActor ? mCurrent : nullptr;
    if (scope && scope->mCaptured) return scope->mData;

    auto const* stack = item(params);

    auto data   = stack && !stack->isNull() ? CustomModelDataComponent::get(*stack) : std::nullopt;
    auto result = data ? std::make_shared<CustomModelData const>(std::move(*data)) : nullptr;
    if (scope) {
        scope->mData     = result;
        scope->mCaptured = true;
    }

    return result;
}

} // namespace companion
