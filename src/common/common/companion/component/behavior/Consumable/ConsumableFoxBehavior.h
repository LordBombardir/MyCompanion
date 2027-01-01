#pragma once

#include <ll/api/Expected.h>
#include <optional>

class EatCarriedItemGoal;
class Mob;

namespace companion {

ll::Expected<> registerConsumableFoxHooks();
void           unregisterConsumableFoxHooks();
ll::Expected<> registerFoxPickupHooks();
void           unregisterFoxPickupHooks();

class ConsumableFoxBehavior final {
public:
    // An empty decision leaves the native goal in charge.
    [[nodiscard]] static std::optional<bool> canUse(EatCarriedItemGoal& goal);
    [[nodiscard]] static std::optional<bool> canContinue(Mob& mob);
    [[nodiscard]] static bool                tick(Mob& mob);
};

} // namespace companion
