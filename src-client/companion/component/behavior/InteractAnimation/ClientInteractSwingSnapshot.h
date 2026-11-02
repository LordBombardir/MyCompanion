#pragma once

#include "companion/component/behavior/InteractAnimation/InteractSwingOperation.h"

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
    [[nodiscard]] std::optional<ClientInteractSwingSnapshot> started(std::optional<InteractSwingState> state) const;

private:
    struct Progress {
        int   mTime;
        bool  mSwinging;
        float mCurrent;
        float mPrevious;
    };

    ClientInteractSwingSnapshot(
        WeakEntityRef                     owner,
        Level const&                      level,
        std::optional<InteractSwingState> state,
        Progress                          progress,
        int                               nativeDuration
    );

    [[nodiscard]] Progress advance(int duration, std::uint64_t elapsedTicks) const;
    [[nodiscard]] bool
    apply(Mob& mob, std::optional<InteractSwingState> state, int duration, std::uint64_t elapsedTicks) const;

    WeakEntityRef                     mOwner;
    Level const*                      mLevel;
    std::optional<InteractSwingState> mState;
    Progress                          mProgress;
    int                               mNativeDuration;
};

} // namespace companion
