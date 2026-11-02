#include "companion/component/behavior/Consumable/ConsumableUseContext.h"

namespace companion {

thread_local ConsumableUseContext* ConsumableUseContext::mCurrent = nullptr;

ConsumableUseContext::ConsumableUseContext(Player const& player) : mPlayer(&player), mPrevious(mCurrent) {
    mCurrent = this;
}

ConsumableUseContext::~ConsumableUseContext() { mCurrent = mPrevious; }

void ConsumableUseContext::markUsed(Player const& player) {
    for (auto* context = mCurrent; context; context = context->mPrevious) {
        if (context->mPlayer == &player) {
            context->mUsed = true;
            return;
        }
    }
}

} // namespace companion
