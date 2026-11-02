#pragma once

#include "companion/component/behavior/UseCooldown/UseCooldownContext.h"

#include <mc/deps/ecs/WeakEntityRef.h>

#include <optional>

namespace companion {

class KineticReleaseContext final {
public:
    explicit KineticReleaseContext(Player& player) noexcept;
    void finish() noexcept;

    KineticReleaseContext(KineticReleaseContext const&)            = delete;
    KineticReleaseContext& operator=(KineticReleaseContext const&) = delete;

private:
    Player*                           mPlayer = nullptr;
    std::optional<WeakEntityRef>      mOwner;
    std::optional<UseCooldownContext> mCooldown;
    bool                              mFinished = false;
};

} // namespace companion
