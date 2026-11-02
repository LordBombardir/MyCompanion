#pragma once

#include "companion/component/structs/LodestoneTracker.h"

#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/deps/game_refs/WeakRef.h>
#include <mc/world/item/CompassSpriteCalculator.h>

#include <array>
#include <cstdint>
#include <mutex>
#include <optional>
#include <vector>

class Mob;
class Actor;
class ItemActor;
class BlockPos;
class BlockSource;
class Dimension;

namespace companion {

// Each holder/target has its own native wobble state. No shared Item or native
// spawn/recovery calculator is changed, and weak references do not retain actors.
class LodestoneCompassFrames final {
public:
    [[nodiscard]] int frame(Mob& holder, LodestoneTracker const& tracker);
    [[nodiscard]] int droppedFrame(ItemActor& actor, LodestoneTracker const& tracker, float frameAlpha);
    [[nodiscard]] int displayFrame(
        BlockSource const&      region,
        BlockPos const&         position,
        std::uint8_t            facing,
        LodestoneTracker const& tracker
    );
    void clear();

private:
    [[nodiscard]] int
    actorFrame(Actor& holder, LodestoneTracker const& tracker, std::optional<float> yaw = std::nullopt);

    struct Entry {
        WeakEntityRef                           mHolder;
        std::optional<LodestoneTracker::Target> mTarget;
        int                                     mDimension;
        std::optional<int>                      mLastTick;
        CompassSpriteCalculator                 mCalculator{};
    };

    struct DisplayEntry {
        WeakRef<Dimension>                      mDimension;
        std::array<int, 3>                      mPosition;
        std::uint8_t                            mFacing;
        std::optional<LodestoneTracker::Target> mTarget;
        std::optional<std::uint64_t>            mLastTick;
        CompassSpriteCalculator                 mCalculator{};
    };

    static constexpr size_t kMaxEntries = 256;

    std::mutex                mMutex;
    std::vector<Entry>        mEntries;
    std::vector<DisplayEntry> mDisplays;
};

} // namespace companion
