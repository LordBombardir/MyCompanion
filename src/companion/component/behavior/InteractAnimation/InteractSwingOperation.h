#pragma once

#include "companion/component/structs/InteractAnimation.h"

#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/world/actor/ActorSwingSource.h>
#include <mc/world/item/HandSlot.h>

#include <functional>
#include <optional>
#include <utility>

class Mob;

namespace companion {

struct InteractSwingState {
    InteractAnimation mAnimation;
    HandSlot          mHand;
    int               mModifiedDuration;

    [[nodiscard]] bool isReplicable() const noexcept;
};

// A start attempt owns a snapshot, while the accepted swing outlives this scope.
// Rejected starts and exceptions retain the previous swing. Nested successful
// starts on the same actor supersede the outer attempt.
class InteractSwingOperation final {
public:
    InteractSwingOperation(Mob& mob, ActorSwingSource source, HandSlot hand);
    ~InteractSwingOperation();

    InteractSwingOperation(InteractSwingOperation const&)            = delete;
    InteractSwingOperation& operator=(InteractSwingOperation const&) = delete;

    template <class Start>
    [[nodiscard]] static bool run(Mob& mob, ActorSwingSource source, HandSlot hand, Start&& start) {
        InteractSwingOperation operation(mob, source, hand);
        if (operation.shouldSuppress()) return false;

        bool const accepted = std::forward<Start>(start)();
        operation.finish(accepted);
        return accepted;
    }

    [[nodiscard]] static std::optional<InteractSwingState> state(Mob const& mob);

    [[nodiscard]] static std::optional<int> durationOverride(Mob const& mob, HandSlot hand);
    [[nodiscard]] static int                nativeDuration(Mob const& mob, HandSlot hand);

    // Reconcile an existing client swing without invoking native start/packets.
    // The caller restores the matching native progress after this succeeds.
    [[nodiscard]] static bool
    replaceState(Mob& mob, WeakEntityRef const& owner, std::optional<InteractSwingState> state);

    // Only a client may replay an accepted server snapshot. The packet handler
    // must authenticate its peer and resolve the actor in that connection first.
    // Native swing eligibility still decides whether the start is accepted.
    template <class Start>
    [[nodiscard]] static bool runReplicated(
        Mob&                         mob,
        ActorSwingSource             source,
        InteractSwingState const&    state,
        Start&&                      start,
        std::function<bool()> const* validation = nullptr
    ) {
        if (!canReplicate(mob, source, state) || (validation && !(*validation)())) return false;
        InteractSwingOperation operation(mob, source, state.mHand, state, validation);

        bool const accepted = std::forward<Start>(start)();

        operation.finish(accepted);
        return accepted;
    }

    // A successful ordinary server swing must not decode a stale local item.
    template <class Start>
    [[nodiscard]] static bool runReplicatedNative(
        Mob&                         mob,
        ActorSwingSource             source,
        HandSlot                     hand,
        Start&&                      start,
        std::function<bool()> const* validation = nullptr
    ) {
        if (!canReplicate(mob, source, hand) || (validation && !(*validation)())) return false;
        InteractSwingOperation operation(mob, source, hand, std::nullopt, validation);

        bool const accepted = std::forward<Start>(start)();

        operation.finish(accepted);
        return accepted;
    }

private:
    InteractSwingOperation(
        Mob&                              mob,
        ActorSwingSource                  source,
        HandSlot                          hand,
        std::optional<InteractSwingState> state,
        std::function<bool()> const*      validation
    );

    [[nodiscard]] static bool canReplicate(Mob const& mob, ActorSwingSource source, InteractSwingState const& state);
    [[nodiscard]] static bool canReplicate(Mob const& mob, ActorSwingSource source, HandSlot hand);
    [[nodiscard]] bool        shouldSuppress() const;
    [[nodiscard]] bool        isCurrent() const;
    void                      finish(bool accepted);

    Mob&                              mMob;
    ActorSwingSource                  mSource;
    HandSlot                          mHand;
    std::optional<WeakEntityRef>      mOwner;
    std::optional<InteractSwingState> mCandidate;
    InteractSwingOperation*           mPrevious;
    bool                              mSuperseded = false;
    bool                              mReplicated = false;
    std::function<bool()> const*      mValidation = nullptr;

    static thread_local InteractSwingOperation* mCurrent;
};

[[nodiscard]] ll::Expected<> enableInteractAnimationRuntime();
void                         disableInteractAnimationRuntime();
ll::Expected<>               registerSwingHooks();
void                         unregisterSwingHooks();
[[nodiscard]] int            readSwingDuration(Mob const& mob, HandSlot hand);

} // namespace companion
