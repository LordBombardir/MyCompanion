#pragma once

#include "companion/component/types/FoodComponent.h"

class Player;
class ItemStack;
struct ItemOnUseResult;
enum class HandSlot : unsigned char;

namespace companion {

ll::Expected<> registerNativeFoodUseHook();
void           unregisterNativeFoodUseHook();
ll::Expected<> registerFeedingHook();
void           unregisterFeedingHook();

class FoodBehavior final {
public:
    [[nodiscard]] static bool canEat(Player const& player, Food const& food);
    [[nodiscard]] static bool tryStartUse(ItemOnUseResult& result, ItemStack& item, Player& player, HandSlot hand);
    [[nodiscard]] static int  getHealing(Food const& food, std::string_view actorType);
    static void               addSaturation(Player& player, float amount);
};

} // namespace companion
