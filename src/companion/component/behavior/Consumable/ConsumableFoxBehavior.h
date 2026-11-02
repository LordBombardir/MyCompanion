#pragma once

#include <optional>

class EatCarriedItemGoal;
class Mob;

namespace companion {

class ConsumableFoxBehavior final {
public:
    // An empty decision leaves the native goal in charge.
    [[nodiscard]] static std::optional<bool> canUse(EatCarriedItemGoal& goal);
    [[nodiscard]] static std::optional<bool> canContinue(Mob& mob);
    [[nodiscard]] static bool                tick(Mob& mob);
};

} // namespace companion
