#include "companion/component/behavior/LodestoneTracker/LodestoneCompassFrames.h"

#include "companion/component/behavior/LodestoneTracker/LodestoneTargetResolver.h"

#include <mc/world/actor/Mob.h>
#include <mc/world/actor/item/ItemActor.h>
#include <mc/world/level/BlockPos.h>
#include <mc/world/level/BlockSource.h>
#include <mc/world/level/ILevel.h>
#include <mc/world/level/Tick.h>
#include <mc/world/level/dimension/Dimension.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace companion {

namespace {

int updateFrame(
    CompassSpriteCalculator&                       calculator,
    ILevel const&                                  level,
    BlockSource const&                             region,
    int                                            viewDimension,
    std::optional<LodestoneTracker::Target> const& target,
    float                                          x,
    float                                          z,
    float                                          yaw,
    bool                                           flipped
) {
    bool spin = true;

    BlockPos position{};
    if (target) {
        auto const id = LodestoneTargetResolver::resolveDimension(level.getDimensionManager(), target->mDimension);

        spin     = !id || static_cast<int>(*id) != viewDimension;
        position = BlockPos(target->mPos[0], target->mPos[1], target->mPos[2]);
    }

    return calculator.updateFromPosition(&region, position, x, z, yaw, flipped, false, spin);
}

} // namespace

int LodestoneCompassFrames::frame(Mob& holder, LodestoneTracker const& tracker) { return actorFrame(holder, tracker); }

int LodestoneCompassFrames::droppedFrame(ItemActor& actor, LodestoneTracker const& tracker, float frameAlpha) {
    if (actor.mRemoved || !std::isfinite(frameAlpha)) return 0;

    float yaw = 0;
    if (!actor.mIsInItemFrame) {
        // Match ItemRenderer::render (26.51.1, 0x55AAC48..0x55AAD97),
        // including its half-tick adjustment and optional initial camera yaw.
        constexpr float kRadiansToDegrees = 57.2957763671875f;
        yaw = std::max((static_cast<float>(actor.mAge) + frameAlpha) * 0.05f - 0.025f, 0.0f) * kRadiansToDegrees;

        auto const& adjustment = actor.mRenderAdjustments.get();
        if (adjustment && adjustment->mUseAdjustments) yaw += adjustment->mFirstRenderedYaw;
    }

    if (!std::isfinite(yaw)) return 0;
    // Native compass arithmetic converts yaw to an int. Keep long-lived item
    // ages within that range without changing their periodic direction.
    return actorFrame(actor, tracker, std::fmod(yaw, 360.0f));
}

int LodestoneCompassFrames::actorFrame(
    Actor&                  holder,
    LodestoneTracker const& tracker,
    std::optional<float>    overrideYaw
) {
    if (holder.mRemoved) return 0;

    auto dimension = holder.mDimension->lock();
    if (!dimension) return 0;

    auto const& position = holder.getPosition();

    float const yaw = overrideYaw ? *overrideYaw : holder.getRotation().y;
    if (!std::isfinite(position.x) || !std::isfinite(position.z) || !std::isfinite(yaw)) return 0;

    std::lock_guard lock(mMutex);
    std::erase_if(mEntries, [](Entry const& entry) { return !entry.mHolder.tryUnwrap(); });

    int const viewDimension = static_cast<int>(holder.getDimensionId());

    auto entry = std::find_if(mEntries.begin(), mEntries.end(), [&](Entry const& candidate) {
        auto actor = candidate.mHolder.tryUnwrap();
        return actor && &*actor == &holder && candidate.mTarget == tracker.mTarget
            && candidate.mDimension == viewDimension;
    });

    if (entry != mEntries.end()) {
        // Keep most recently rendered targets at the back for bounded eviction.
        std::rotate(entry, entry + 1, mEntries.end());
    } else {
        if (mEntries.size() == kMaxEntries) {
            mEntries.erase(mEntries.begin());
        }

        mEntries.push_back({holder.getEntityContext().getWeakRef(), tracker.mTarget, viewDimension});
    }

    auto& state = mEntries.back();

    int const tick = holder.mTickCount;
    if (state.mLastTick == tick) {
        return state.mCalculator.mFrame;
    }

    state.mLastTick = tick;

    // Client actors need the actual ILevel interface, not Actor::getLevel's
    // server-only reinterpret_cast. The pinned dimension keeps this view alive.
    ILevel const& level = dimension->mLevel;

    auto const& region = dimension->getBlockSourceFromMainChunkSource();
    return updateFrame(
        state.mCalculator,
        level,
        region,
        viewDimension,
        tracker.mTarget,
        position.x,
        position.z,
        yaw,
        false
    );
}

int LodestoneCompassFrames::displayFrame(
    BlockSource const&      region,
    BlockPos const&         position,
    std::uint8_t            facing,
    LodestoneTracker const& tracker
) {
    if (facing > 5) return 0;

    auto const&   dimension = region.getDimension();
    ILevel const& level     = dimension.mLevel;

    auto owner  = level.getDimension(region.getDimensionId());
    auto pinned = owner.lock();
    if (!pinned || &*pinned != &dimension) return 0;

    std::lock_guard lock(mMutex);
    std::erase_if(mDisplays, [](DisplayEntry const& entry) { return !entry.mDimension.lock(); });

    std::array<int, 3> const key{position.x, position.y, position.z};

    auto entry = std::find_if(mDisplays.begin(), mDisplays.end(), [&](DisplayEntry const& candidate) {
        auto value = candidate.mDimension.lock();
        return value && &*value == &dimension && candidate.mPosition == key && candidate.mFacing == facing
            && candidate.mTarget == tracker.mTarget;
    });

    if (entry != mDisplays.end()) {
        std::rotate(entry, entry + 1, mDisplays.end());
    } else {
        if (mDisplays.size() == kMaxEntries) {
            mDisplays.erase(mDisplays.begin());
        }

        mDisplays.push_back({std::move(owner), key, facing, tracker.mTarget});
    }

    auto& state = mDisplays.back();

    auto const tick = level.getCurrentTick().tickID;
    if (state.mLastTick == tick) {
        return state.mCalculator.mFrame;
    }

    state.mLastTick = tick;

    // Native frame/shelf tick helper, 26.51.1: yaw table 0xE943BC8;
    // the downward-facing case mirrors X (0x4ACD394), all others do not.
    constexpr std::array<float, 6> kYaw{0, 180, 0, 180, 270, 90};
    return updateFrame(
        state.mCalculator,
        level,
        region,
        static_cast<int>(region.getDimensionId()),
        tracker.mTarget,
        static_cast<float>(position.x),
        static_cast<float>(position.z),
        kYaw[facing],
        facing == 0
    );
}

void LodestoneCompassFrames::clear() {
    std::lock_guard lock(mMutex);
    mEntries.clear();
    mDisplays.clear();
}

} // namespace companion
