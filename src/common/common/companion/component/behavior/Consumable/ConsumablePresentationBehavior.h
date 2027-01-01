#pragma once

#include "companion/component/types/ConsumableComponent.h"

class Player;
class Actor;

namespace companion {

ll::Expected<> registerConsumableFeedHook();
void           unregisterConsumableFeedHook();

class ConsumablePresentationBehavior final {
public:
    static void tick(Player& player);
    static void finish(Player& player, ItemStackBase const& source, Consumable const& config);
    static void show(Actor& actor, ItemStackBase const& source, Consumable const& config, int particleCount);
    [[nodiscard]] static bool replacesNativeFeed(Player& player);

private:
    [[nodiscard]] static std::optional<Consumable> activeConfig(Player& player);
    static void particles(Actor& actor, ItemStackBase const& source, Consumable const& config, int count);
};

} // namespace companion
