#pragma once

#include "companion/component/structs/SoundEvent.h"

#include <mc/deps/core/math/Vec3.h>
#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/world/level/dimension/DimensionType.h>

#include <optional>

class Actor;
class Level;

namespace companion {

// Snapshot before native callbacks; publish only if that same owner/world survives.
class KineticSoundAttempt final {
public:
    KineticSoundAttempt(Actor& owner, std::optional<SoundEvent> const& sound) noexcept;
    KineticSoundAttempt(KineticSoundAttempt const&)            = delete;
    KineticSoundAttempt& operator=(KineticSoundAttempt const&) = delete;
    void                 finish() noexcept;

private:
    Actor*                       mActor = nullptr;
    Level const*                 mLevel = nullptr;
    std::optional<WeakEntityRef> mOwner;
    std::optional<DimensionType> mDimension;
    std::optional<SoundEvent>    mSound;
    Vec3                         mPosition{};
    bool                         mFinished = false;
};

} // namespace companion
