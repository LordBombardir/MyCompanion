#pragma once

#include "companion/component/types/FoodComponent.h"

class Player;
class ItemStack;
struct ItemOnUseResult;

namespace companion {

class FoodBehavior final {
public:
    [[nodiscard]] static bool canEat(Player const& player, Food const& food);
    [[nodiscard]] static bool tryStartUse(ItemOnUseResult& result, ItemStack& item, Player& player);
    [[nodiscard]] static int  getHealing(Food const& food, std::string_view actorType);
    static void               addSaturation(Player& player, float amount);
};

} // namespace companion
