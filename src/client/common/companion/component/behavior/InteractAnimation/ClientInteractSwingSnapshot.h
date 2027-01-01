#pragma once

#include "companion/component/behavior/InteractAnimation/InteractSwingOperation.h"

#include <array>
#include <cstdint>
#include <optional>

class Level;

namespace companion {

// A prediction checkpoint belongs to one entity in one client world. Restoring
// it advances the native counters instead of starting another native swing.
class ClientInteractSwingSnapshot final {
public:
    [[nodiscard]] static std::optional<ClientInteractSwingSnapshot> capture(Mob& mob);

    [[nodiscard]] bool restore(Mob& mob, std::uint64_t elapsedTicks) const;
    [[nodiscard]] bool correct(Mob& mob, std::optional<InteractSwingState> state, std::uint64_t elapsedTicks) const;

    [[nodiscard]] std::optional<ClientInteractSwingSnapshot> confirmed(std::optional<InteractSwingState> state) const;
    [[nodiscard]] std::optional<ClientInteractSwingSnapshot>
    started(HandSlot hand, std::optional<InteractSwingState> state) const;

private:
    struct Progress {
        int                     mTime;
        std::optional<HandSlot> mSwingingHand;
        float                   mCurrent;
        float                   mPrevious;
    };

    ClientInteractSwingSnapshot(
        WeakEntityRef                     owner,
        Level const&                      level,
        std::optional<InteractSwingState> state,
        Progress                          progress,
        std::array<int, 2>                nativeDurations
    );

    [[nodiscard]] Progress advance(int duration, std::uint64_t elapsedTicks) const;
    [[nodiscard]] int      nativeDuration() const;
    [[nodiscard]] bool
    apply(Mob& mob, std::optional<InteractSwingState> state, int duration, std::uint64_t elapsedTicks) const;

    WeakEntityRef                     mOwner;
    Level const*                      mLevel;
    std::optional<InteractSwingState> mState;
    Progress                          mProgress;
    std::array<int, 2>                mNativeDurations;
};

} // namespace companion
