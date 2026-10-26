#include "companion/component/behavior/Profile/ProfileTexturePlayback.h"

#include <cmath>

namespace companion {

ProfileTexturePlayback::ProfileTexturePlayback(uint64_t seed) : mSeed(seed) {}

double ProfileTexturePlayback::random(BlinkState& state) {
    state.mRandom ^= state.mRandom >> 12;
    state.mRandom ^= state.mRandom << 25;
    state.mRandom ^= state.mRandom >> 27;
    return static_cast<double>((state.mRandom * 2685821657736338717ULL) >> 11) / 9007199254740992.0;
}

bool ProfileTexturePlayback::sampleBlink(BlinkState& state, double seconds) {
    constexpr double kSamplePeriod = 1.0 / 60.0;
    constexpr double kMaxCatchUp   = 60.0;
    if (seconds - state.mNextSample > kMaxCatchUp) {
        state.mNextSample = seconds;
        state.mLastBlink  = seconds;
        state.mBlinking   = false;
    }

    while (state.mNextSample <= seconds) {
        auto const time    = state.mNextSample;
        state.mNextSample += kSamplePeriod;
        if (state.mBlinking) {
            state.mLastBlink = time;
            if (time > state.mEnd) {
                state.mBlinking = false;
            }
        } else {
            // persona.blink evaluates both random expressions on every open-state
            // update; choosing the 3..40-second threshold once makes blinks too rare.
            // A fixed simulation rate keeps repeated render calls and FPS from
            // changing the blink frequency.
            auto const end = time + random(state) * .2;
            if (time > state.mLastBlink + 3.0 + random(state) * 37.0) {
                state.mEnd      = end;
                state.mBlinking = true;
            }
        }
    }

    return state.mBlinking;
}

std::array<uint32_t, 3>
ProfileTexturePlayback::sample(std::span<ProfileTextureAnimation const> animations, double seconds) {
    std::array<uint32_t, 3> frames{};
    if (!std::isfinite(seconds) || seconds < 0 || animations.size() > frames.size()) {
        return frames;
    }

    if (seconds < mLastTime) {
        mBlinks = {};
    }

    mLastTime = seconds;

    for (size_t i = 0; i < animations.size(); ++i) {
        auto const& animation = animations[i];
        if (animation.mFrames < 2 || animation.mFrames > ProfileTextureAnimation::kMaxFrames) {
            continue;
        }

        if (animation.mExpression == ProfileAnimationExpression::Linear) {
            // Vanilla persona render controllers use floor(query.life_time * 7).
            frames[i] = static_cast<uint32_t>(std::fmod(std::floor(seconds * 7.0), animation.mFrames));
        } else if (animation.mExpression == ProfileAnimationExpression::Blinking && animation.mFrames % 2 == 0) {
            auto& blink = mBlinks[i];
            if (blink.mRandom == 0) {
                blink.mRandom = (mSeed ^ (0x9E3779B97F4A7C15ULL * (i + 1))) | 1;
            }

            frames[i] = sampleBlink(blink, seconds) ? animation.mFrames / 2 : 0;
        }
    }

    return frames;
}

} // namespace companion
