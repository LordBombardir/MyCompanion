#include "companion/component/behavior/LodestoneTracker/LodestoneTrackerBehavior.h"

#include "companion/component/behavior/LodestoneTracker/LodestoneTargetResolver.h"
#include "companion/component/types/LodestoneTrackerComponent.h"

#include <mc/deps/shared_types/legacy/actor/ArmorSlot.h>
#include <mc/world/actor/player/Inventory.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/Tick.h>

#include <array>
#include <cstdint>

namespace companion {

namespace {
constexpr std::uint64_t kCheckInterval = 20;
}

bool LodestoneTrackerBehavior::isCompass(ItemStackBase const& stack) {
    if (stack.isNull() || !stack.mItem) return false;

    auto const       name = stack.getRawNameId();
    std::string_view id(name);

    if (id.starts_with("minecraft:")) id.remove_prefix(10);

    return id == "compass" || id == "lodestone_compass";
}

bool LodestoneTrackerBehavior::shouldRemove(ItemStackBase const& stack, Level& level) {
    if (level.isClientSide()) return false;

    auto const tracker = LodestoneTrackerComponent::get(stack);
    return tracker && tracker->mTracked && tracker->mTarget && isCompass(stack)
        && LodestoneTargetResolver::query(level, *tracker->mTarget) == LodestoneTargetState::Missing;
}

void LodestoneTrackerBehavior::tick(Player& player) {
    if (player.isClientSide()) return;

    auto& level = player.getLevel();
    if (level.isClientSide() || level.getCurrentTick().tickID % kCheckInterval != 0) return;

    LodestoneTrackerComponent const component;

    auto&     inventory = player.getInventory();
    int const size      = inventory.getContainerSize();
    for (int slot = 0; slot < size; ++slot) {
        auto const& stack = inventory.getItem(slot);
        if (!shouldRemove(stack, level)) continue;

        ItemStack updated(stack);
        component.remove(updated);

        inventory.setItem(slot, updated);
    }

    auto const& offhand = player.getOffhandSlot();
    if (shouldRemove(offhand, level)) {
        ItemStack updated(offhand);
        component.remove(updated);

        player.setOffhandSlot(updated);
    }

    using Slot = SharedTypes::Legacy::ArmorSlot;
    constexpr std::array kSlots{Slot::Head, Slot::Torso, Slot::Legs, Slot::Feet, Slot::Body};
    for (auto slot : kSlots) {
        auto const& stack = player.getArmor(slot);
        if (!shouldRemove(stack, level)) continue;

        ItemStack updated(stack);
        component.remove(updated);

        player.setArmor(slot, updated);
    }
}

} // namespace companion
