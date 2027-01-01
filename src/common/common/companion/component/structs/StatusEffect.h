#pragma once

#include "companion/api/Export.h"

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTagVariant.h>
#include <mc/world/effect/MobEffectIds.h>

namespace companion {

/**
 * @brief Status effect with Bedrock effect IDs and duration in ticks.
 *
 * @details Infinite duration is -1. Java hidden_effect chains are not native Bedrock effect state.
 * show_icon maps to Bedrock's screen texture animation flag; particles have their own visibility flag.
 */
struct StatusEffect {
    MobEffectIds mId = MobEffectIds::Empty;
    int          mDuration{};
    int          mAmplifier{};
    bool         mAmbient{};
    bool         mShowParticles = true;
    bool         mShowIcon      = true;

    MYCOMPANION_NDAPI CompoundTag                       toNbt() const;
    MYCOMPANION_NDAPI static ll::Expected<StatusEffect> parse(CompoundTagVariant const& raw);
};

} // namespace companion
