#include "companion/component/behavior/InteractAnimation/ClientInteractSwingSnapshot.h"

#include <mc/world/actor/Mob.h>
#include <mc/world/level/Level.h>

#include <cmath>
#include <utility>

namespace companion {

ClientInteractSwingSnapshot::ClientInteractSwingSnapshot(
    WeakEntityRef                     owner,
    Level const&                      level,
    std::optional<InteractSwingState> state,
    Progress                          progress,
    std::array<int, 2>                nativeDurations
)
: mOwner(std::move(owner)),
  mLevel(&level),
  mState(std::move(state)),
  mProgress(progress),
  mNativeDurations(nativeDurations) {}

std::optional<ClientInteractSwingSnapshot> ClientInteractSwingSnapshot::capture(Mob& mob) {
    if (mob.mRemoved || !mob.isClientSide() || !mob.isLocalPlayer()) return std::nullopt;

    auto const  owner = mob.getEntityContext().getWeakRef();
    auto const* level = &mob.getLevel();
    auto const  state = InteractSwingOperation::state(mob);

    Progress const progress{mob.mSwingTime, mob.mSwingingHand.get(), mob.mAttackAnim, mob.mOAttackAnim};
    if (progress.mTime < -1 || !std::isfinite(progress.mCurrent) || !std::isfinite(progress.mPrevious)) {
        return std::nullopt;
    }

    // Do not duplicate native Item::getSwingDuration/effect rules. Mask only
    // this component's duration override while going through the exported API.
    std::array const durations{
        InteractSwingOperation::nativeDuration(mob, HandSlot::Mainhand),
        InteractSwingOperation::nativeDuration(mob, HandSlot::Offhand),
    };

    auto entity = owner.tryUnwrap();
    if (!entity || &*entity != &mob || mob.mRemoved || &mob.getLevel() != level) {
        return std::nullopt;
    }

    return ClientInteractSwingSnapshot(owner, *level, state, progress, durations);
}

int ClientInteractSwingSnapshot::nativeDuration() const {
    return mNativeDurations[mProgress.mSwingingHand == HandSlot::Offhand ? 1 : 0];
}

ClientInteractSwingSnapshot::Progress
ClientInteractSwingSnapshot::advance(int duration, std::uint64_t elapsedTicks) const {
    auto initial = mProgress;

    auto const originalDuration = mState ? mState->mModifiedDuration : nativeDuration();
    if (duration != originalDuration && initial.mSwingingHand && initial.mTime >= 0) {
        initial.mCurrent = initial.mTime < duration ? static_cast<float>(initial.mTime) / duration : 0.0f;
        // Counter zero is the first native tick after start. Its previous
        // endpoint can still belong to the interrupted swing, not this one.
        if (initial.mTime > 0)
            initial.mPrevious = initial.mTime <= duration ? static_cast<float>(initial.mTime - 1) / duration : 0.0f;
        if (initial.mTime >= duration) {
            initial.mTime = 0;
            initial.mSwingingHand.reset();
        }
    }

    if (elapsedTicks == 0) return initial;

    // Mob::baseTick copies current -> previous; aiStep then increments the
    // counter and resets both counter/flag when duration has been reached.
    auto const at = [&](std::uint64_t ticks) -> Progress {
        if (ticks == 0) return initial;

        auto const remaining = static_cast<std::int64_t>(duration) - initial.mTime;
        if (!initial.mSwingingHand || remaining <= 0 || ticks >= static_cast<std::uint64_t>(remaining)) {
            return {0, std::nullopt, 0.0f, 0.0f};
        }

        auto const time = static_cast<int>(static_cast<std::int64_t>(initial.mTime) + static_cast<std::int64_t>(ticks));
        return {time, initial.mSwingingHand, static_cast<float>(time) / static_cast<float>(duration), 0.0f};
    };

    auto result = at(elapsedTicks);

    result.mPrevious = at(elapsedTicks - 1).mCurrent;
    return result;
}

bool ClientInteractSwingSnapshot::apply(
    Mob&                              mob,
    std::optional<InteractSwingState> state,
    int                               duration,
    std::uint64_t                     elapsedTicks
) const {
    if (mob.mRemoved || !mob.isClientSide() || !mob.isLocalPlayer() || &mob.getLevel() != mLevel) return false;

    auto const progress = advance(duration, elapsedTicks);
    if (!progress.mSwingingHand) state.reset();

    if (!InteractSwingOperation::replaceState(mob, mOwner, std::move(state))) return false;

    mob.mSwingTime    = progress.mTime;
    mob.mSwingingHand = progress.mSwingingHand;
    mob.mAttackAnim   = progress.mCurrent;
    mob.mOAttackAnim  = progress.mPrevious;
    return true;
}

bool ClientInteractSwingSnapshot::restore(Mob& mob, std::uint64_t elapsedTicks) const {
    return apply(mob, mState, mState ? mState->mModifiedDuration : nativeDuration(), elapsedTicks);
}

bool ClientInteractSwingSnapshot::correct(
    Mob&                              mob,
    std::optional<InteractSwingState> state,
    std::uint64_t                     elapsedTicks
) const {
    if (state && !state->isReplicable()) return false;

    auto const duration = state ? state->mModifiedDuration : nativeDuration();
    return apply(mob, std::move(state), duration, elapsedTicks);
}

std::optional<ClientInteractSwingSnapshot>
ClientInteractSwingSnapshot::confirmed(std::optional<InteractSwingState> state) const {
    if (state && !state->isReplicable()) return std::nullopt;

    auto result = *this;

    result.mProgress = advance(state ? state->mModifiedDuration : nativeDuration(), 0);
    result.mState    = std::move(state);
    return result;
}

std::optional<ClientInteractSwingSnapshot>
ClientInteractSwingSnapshot::started(HandSlot hand, std::optional<InteractSwingState> state) const {
    if (state && !state->isReplicable()) return std::nullopt;

    auto result = *this;

    result.mProgress.mTime         = -1;
    result.mProgress.mSwingingHand = hand;
    result.mState                  = std::move(state);
    return result;
}

} // namespace companion
