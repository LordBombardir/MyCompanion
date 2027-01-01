#pragma once

#include "companion/profile/ProfileTextureAnimation.h"

#include <array>

namespace companion {

class ProfileTexturePlayback final {
    struct BlinkState {
        uint64_t mRandom     = 0;
        double   mNextSample = 0;
        double   mLastBlink  = 0;
        double   mEnd        = 0;
        bool     mBlinking   = false;
    };
    std::array<BlinkState, 3> mBlinks{};
    uint64_t                  mSeed;
    double                    mLastTime = -1;

    static double random(BlinkState& state);
    static bool   sampleBlink(BlinkState& state, double seconds);

public:
    explicit ProfileTexturePlayback(uint64_t seed = 1);

    std::array<uint32_t, 3> sample(std::span<ProfileTextureAnimation const> animations, double seconds);
};

} // namespace companion
