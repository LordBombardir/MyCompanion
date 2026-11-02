#include "companion/component/behavior/Food/FoodBehavior.h"
#include "companion/component/behavior/Food/FoodContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStack.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerEatStackFoodHook,
    ll::memory::HookPriority::Normal,
    Player,
    static_cast<void (Player::*)(ItemStack const&)>(&Player::eat),
    void,
    ItemStack const& item
) {
    FoodContext const context(item, this);
    origin(item);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerEatNutritionFoodHook,
    ll::memory::HookPriority::Normal,
    Player,
    static_cast<void (Player::*)(int, float)>(&Player::eat),
    void,
    int   nutrition,
    float saturationModifier
) {
    if (auto const food = FoodContext::getEatingFood(*this)) {
        // Let native eating set hunger and saturation limits, then add absolute saturation.
        // A multiplier cannot represent nutrition=0 with non-zero saturation.
        origin(food->mNutrition, 0.0f);

        FoodBehavior::addSaturation(*this, food->mSaturation);
        return;
    }

    origin(nutrition, saturationModifier);
}

} // namespace companion
