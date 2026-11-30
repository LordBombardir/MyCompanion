#pragma once

#include <ll/api/Expected.h>

#include <optional>
#include <string>

class BlockPos;
class BlockSource;
class ItemStack;
class ItemStackBase;
class Level;
class Player;

namespace companion {

ll::Expected<> registerLodestoneLinkHook();
void           unregisterLodestoneLinkHook();

class LodestoneTrackerBehavior final {
public:
    [[nodiscard]] static bool isCompass(ItemStackBase const& stack);
    [[nodiscard]] static bool shouldRemove(ItemStackBase const& stack, Level& level);

    [[nodiscard]] static std::optional<std::string> getName(ItemStackBase const& stack);

    static void onLinked(ItemStack& stack, BlockSource& region, BlockPos const& position);
    static void tick(Player& player);
};

} // namespace companion
