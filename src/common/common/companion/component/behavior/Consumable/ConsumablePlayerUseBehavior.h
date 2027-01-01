#pragma once

#include <optional>

class ItemStack;
class Player;

namespace companion {

class ConsumablePlayerUseBehavior final {
public:
    static void afterStart(Player& player, ItemStack const& source, std::optional<int> customDuration);
    static void afterStop(Player& player);
};

} // namespace companion
