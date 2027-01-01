#include "companion/component/behavior/Food/FoodContext.h"

#include "companion/component/behavior/Consumable/ConsumableBehavior.h"
#include "companion/component/behavior/Food/FoodBehavior.h"

#include <mc/world/actor/player/Player.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/query/ItemOnUseResult.h>

namespace companion {

thread_local FoodContext* FoodContext::mCurrent = nullptr;

FoodContext::FoodContext(ItemStackBase const& stack, Player const* eatingPlayer)
: mItem(stack.mItem.get()),
  mEatingPlayer(eatingPlayer),
  mFood(FoodComponent::get(stack)),
  mPrevious(mCurrent) {
    if (mFood) mAdapter.mFood = *mFood;
    mCurrent = this;
}

FoodContext::~FoodContext() { mCurrent = mPrevious; }

IFoodItemComponent* FoodContext::adapt(Item const& item, IFoodItemComponent* native) {
    // The innermost operation masks outer operations, including another stack of the same Item.
    auto* context = mCurrent;
    if (!native || !context || context->mItem != &item || !context->mFood) return native;
    if (native != &context->mAdapter) context->mAdapter.mOriginal = native;
    return &context->mAdapter;
}

std::optional<Food> FoodContext::getEatingFood(Player const& player) {
    for (auto* context = mCurrent; context; context = context->mPrevious) {
        if (context->mEatingPlayer == &player) return context->mFood;
    }

    return std::nullopt;
}

int FoodContext::NativeFood::getNutrition() const { return mFood.mNutrition; }

float FoodContext::NativeFood::getSaturationModifier() const {
    return mFood.mNutrition > 0 ? mFood.mSaturation / (2.0f * static_cast<float>(mFood.mNutrition)) : 0.0f;
}

bool FoodContext::NativeFood::canAlwaysEat() const { return mFood.mCanAlwaysEat; }

Item const* FoodContext::NativeFood::eatItem(ItemStack& instance, Actor& actor, Level& level) {
    FoodContext const context(instance);
    return mOriginal->eatItem(instance, actor, level);
}

void FoodContext::NativeFood::use(ItemOnUseResult& result, ItemStack& instance, Player& player, HandSlot hand) {
    if (ConsumableBehavior::tryFoodUse(result, instance, player, hand)) return;
    if (!instance.isNull() && FoodBehavior::canEat(player, mFood)) {
        player.startUsingItem(instance, instance.mItem->getMaxUseDuration(&instance), hand);
        result.mWasUsed           = true;
        result.mStartUsingHandled = true;
    }
}

Item const* FoodContext::NativeFood::useTimeDepleted(
    ItemUseMethod&   method,
    ItemStack const& initial,
    ItemStack&       instance,
    Player&          player,
    Level&           level
) {
    FoodContext const context(initial);
    return mOriginal->useTimeDepleted(method, initial, instance, player, level);
}

} // namespace companion
