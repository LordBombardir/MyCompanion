#pragma once

class BlockActor;
class BlockPos;
class Player;

namespace companion {

class LockBehavior final {
public:
    [[nodiscard]] static bool isContainer(BlockActor const& actor);
    // A consumed interaction prevents native opening and item-use fallback.
    [[nodiscard]] static bool blocksInteraction(Player& player, BlockPos const& position);
};

} // namespace companion
