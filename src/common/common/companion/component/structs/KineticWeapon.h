#pragma once

#include "companion/api/Export.h"
#include "companion/component/structs/SoundEvent.h"

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

namespace companion {

/**
 * @brief Per-stack charge attack settings for `minecraft:kinetic_weapon`.
 */
struct KineticWeapon {
    struct Condition {
        int   mMaxDurationTicks = 0;
        float mMinSpeed         = 0.0f;
        float mMinRelativeSpeed = 0.0f;

        MYCOMPANION_NDAPI CompoundTag toNbt() const;
    };

    // The internal delay is unsigned; condition durations use the sign bit to
    // select unbounded effects instead of a longer timer.
    static constexpr int MaxDelayTicks    = 65535;
    static constexpr int MaxDurationTicks = 32767;

    int                       mDelayTicks = 0;
    std::optional<Condition>  mDamageConditions;
    std::optional<Condition>  mDismountConditions;
    std::optional<Condition>  mKnockbackConditions;
    float                     mForwardMovement  = 0.0f;
    float                     mDamageMultiplier = 1.0f;
    std::optional<SoundEvent> mSound;
    std::optional<SoundEvent> mHitSound;

    MYCOMPANION_NDAPI CompoundTag                        toNbt() const;
    MYCOMPANION_NDAPI static ll::Expected<KineticWeapon> parse(CompoundTagVariant const& raw);
};

} // namespace companion
