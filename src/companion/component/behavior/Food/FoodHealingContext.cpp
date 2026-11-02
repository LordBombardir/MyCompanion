#include "companion/component/behavior/Food/FoodHealingContext.h"

#include <mc/world/actor/Actor.h>

namespace companion {

thread_local FoodHealingContext* FoodHealingContext::mCurrent = nullptr;

FoodHealingContext::FoodHealingContext(ActorUniqueID actor, int nutrition)
: mActor(actor),
  mNutrition(nutrition),
  mPrevious(mCurrent) {
    mCurrent = this;
}

FoodHealingContext::~FoodHealingContext() { mCurrent = mPrevious; }

std::optional<int> FoodHealingContext::getHealing(Actor const& actor) {
    if (mCurrent && mCurrent->mActor == actor.getOrCreateUniqueID()) return mCurrent->mNutrition;
    return std::nullopt;
}

} // namespace companion
