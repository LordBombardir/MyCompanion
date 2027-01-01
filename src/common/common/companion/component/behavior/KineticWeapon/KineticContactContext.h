#pragma once

#include "companion/component/structs/SoundEvent.h"

#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/world/level/dimension/DimensionType.h>

#include <optional>

class Actor;
class Level;
struct DealKineticDamageComponent;

namespace companion {

// Keep the weapon's presentation from the start of a native damage pass. Hurt
// callbacks can replace or clear the active item before contact is confirmed.
class KineticContactContext final {
public:
    KineticContactContext(Actor* owner, DealKineticDamageComponent const& component) noexcept;
    ~KineticContactContext();

    KineticContactContext(KineticContactContext const&)            = delete;
    KineticContactContext& operator=(KineticContactContext const&) = delete;

    [[nodiscard]] static std::optional<SoundEvent>
    hitSound(Actor& owner, DealKineticDamageComponent const& component) noexcept;

private:
    Actor*                            mActor;
    DealKineticDamageComponent const* mComponent;
    Level const*                      mLevel = nullptr;
    std::optional<WeakEntityRef>      mOwner;
    std::optional<DimensionType>      mDimension;
    std::optional<SoundEvent>         mSound;
    KineticContactContext*            mPrevious;

    static thread_local KineticContactContext* mCurrent;
};

} // namespace companion
