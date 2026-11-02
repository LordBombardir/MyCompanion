#pragma once

#include <mc/world/item/HandSlot.h>
#include <optional>

class Actor;
class Item;
class ItemStack;
class ItemStackBase;
class Player;

namespace companion {

class KineticWeaponBehavior final {
public:
    [[nodiscard]] static std::optional<int> durationOverride(ItemStack const& stack, int nativeDuration);
    // Returns true when kinetic use claims this unchanged native operation.
    [[nodiscard]] static bool
    afterNativeUse(ItemStack const& before, ItemStack& stack, Player& player, HandSlot hand = HandSlot::Mainhand);

    static void afterClientFlagUpdate(Actor& actor);

private:
    [[nodiscard]] static bool hasNativeKinetic(ItemStackBase const& stack);
    [[nodiscard]] static bool canStartFallback(ItemStack const& stack, int nativeDuration);
};

} // namespace companion
