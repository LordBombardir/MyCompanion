#include "companion/component/behavior/Consumable/ConsumableCompletionContext.h"

#include "companion/component/behavior/Consumable/ConsumableBehavior.h"
#include "companion/component/behavior/Consumable/ConsumablePresentationBehavior.h"
#include "companion/component/behavior/Consumable/ConsumableUseContext.h"
#include "companion/component/behavior/Consumable/ConsumeEffectBehavior.h"
#include "companion/component/behavior/Food/FoodBehavior.h"

#include <mc/entity/components/ItemInUseComponent.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/components/IFoodItemComponent.h>

namespace companion {

thread_local ConsumableCompletionContext* ConsumableCompletionContext::mCurrent = nullptr;

ConsumableCompletionContext::ConsumableCompletionContext(Player& player, ItemStack const& item)
: mPlayer(player),
  mSource(item),
  mConsumable(ConsumableComponent::get(item)),
  mFood(FoodComponent::get(item)),
  mAllowFallback(ConsumableBehavior::canStartFallback(item) && ConsumableBehavior::nativeDuration(item) <= 0),
  mManagesTimer(false),
  mPrevious(mCurrent) {
    if (!mFood && !item.isNull() && item.mItem) {
        if (auto const* native = item.mItem->getFood()) {
            int const nutrition = native->getNutrition();

            mFood = Food{
                nutrition,
                2.0f * static_cast<float>(nutrition) * native->getSaturationModifier(),
                native->canAlwaysEat()
            };
        }
    }
    mManagesTimer = mConsumable
                 && (mAllowFallback
                     || (item.mItem
                         && (item.mItem->getFood() || item.mItem->mUseAnim == SharedTypes::Legacy::UseAnimation::Eat
                             || item.mItem->mUseAnim == SharedTypes::Legacy::UseAnimation::Drink)));
    if (mManagesTimer) {
        auto const timer = mPlayer.getEntityContext().tryGetComponent<ItemInUseComponent>();
        mReady           = timer && timer->mItem->get() == mSource.mItem.get() && timer->mDuration <= 0;
    }

    mCurrent = this;
}

ConsumableCompletionContext::~ConsumableCompletionContext() { mCurrent = mPrevious; }

bool ConsumableCompletionContext::matches(Player const& player, ItemStackBase const& item) const {
    return &player == &mPlayer && !item.isNull() && mSource.mItem.get() == item.mItem.get() && mSource.matchesItem(item)
        && mSource.hasSameUserData(item);
}

bool ConsumableCompletionContext::isReady() const {
    if (!mManagesTimer) return true;
    return mReady;
}

void ConsumableCompletionContext::onUseItem(Player const& player, ItemStackBase const& item, ItemUseMethod method) {
    if (method != ItemUseMethod::Eat && method != ItemUseMethod::Consume) return;

    auto* context = mCurrent;
    if (context && context->mConsumable && !context->mFinished && context->matches(player, item))
        context->mMethod = method;
}

bool ConsumableCompletionContext::consumeFallback(Player& player, ItemStack& item) {
    auto* context = mCurrent;
    if (!context || !context->mConsumable || !context->mAllowFallback || context->mConsuming || context->mFinished
        || context->mMethod != ItemUseMethod::Unknown || !context->matches(player, item) || !context->isReady()) {
        return false;
    }

    context->mConsuming = true;
    player.useItem(item, ItemUseMethod::Consume, true);
    return context->mMethod == ItemUseMethod::Consume;
}

void ConsumableCompletionContext::finish() {
    if (mFinished) return;
    mFinished = true;

    if (!mConsumable || mMethod == ItemUseMethod::Unknown) return;
    ConsumableUseContext::markUsed(mPlayer);

    if (mPlayer.isClientSide()) return;
    if (mFood && mMethod != ItemUseMethod::Eat) {
        mPlayer.eat(mFood->mNutrition, 0.0f);
        FoodBehavior::addSaturation(mPlayer, mFood->mSaturation);
    }

    ConsumablePresentationBehavior::finish(mPlayer, mSource, *mConsumable);
    ConsumeEffectBehavior::apply(mPlayer, mConsumable->mOnConsumeEffects);
}

} // namespace companion
