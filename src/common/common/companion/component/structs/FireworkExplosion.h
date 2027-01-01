#pragma once

#include "companion/api/Export.h"

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

#include <cstdint>
#include <vector>

namespace companion {

enum class FireworkShape : std::uint8_t { SmallBall, LargeBall, Star, Creeper, Burst };

/**
 * @brief Validated RGB firework description with a native Bedrock palette conversion.
 */
struct FireworkExplosion {
    FireworkShape              mShape = FireworkShape::SmallBall;
    std::vector<std::uint32_t> mColors;
    std::vector<std::uint32_t> mFadeColors;
    bool                       mHasTrail   = false;
    bool                       mHasTwinkle = false;

    MYCOMPANION_NDAPI CompoundTag toNbt() const;
    MYCOMPANION_NDAPI CompoundTag toBedrockNbt() const;
    MYCOMPANION_NDAPI std::uint32_t displayColor() const;

    MYCOMPANION_NDAPI static ll::Expected<FireworkExplosion> parse(CompoundTagVariant const& raw);
    MYCOMPANION_NDAPI static std::uint8_t                    closestNativeColor(std::uint32_t rgb);
};

} // namespace companion
