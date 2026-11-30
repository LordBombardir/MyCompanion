#include "companion/component/behavior/JukeboxPlayable/JukeboxTooltipContext.h"

#include "companion/component/behavior/JukeboxPlayable/JukeboxPlayableRuntime.h"
#include "companion/component/types/JukeboxPlayableComponent.h"

#include <mc/deps/core/string/HashedString.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/item/components/RecordItemComponent.h>

namespace companion {

thread_local JukeboxTooltipContext const* JukeboxTooltipContext::mCurrent = nullptr;

JukeboxTooltipContext::JukeboxTooltipContext(ItemStackBase const* stack) : mStack(stack), mPrevious(mCurrent) {
    mCurrent = this;
}

JukeboxTooltipContext::~JukeboxTooltipContext() { mCurrent = mPrevious; }

bool JukeboxTooltipContext::replacesNativeDescription(RecordItemComponent const& record) {
    auto const* stack = mCurrent ? mCurrent->mStack : nullptr;
    if (!isJukeboxPlayableRuntimeEnabled() || !stack || stack->isNull() || !stack->mItem
        || !JukeboxPlayableComponent::get(*stack) || !stack->mItem->isComponentBased()) {
        return false;
    }

    static HashedString const recordId{"minecraft:record"};
    return stack->mItem->getComponent(recordId) == &record;
}

} // namespace companion
