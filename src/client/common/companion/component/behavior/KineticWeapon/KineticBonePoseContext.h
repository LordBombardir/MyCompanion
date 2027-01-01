#pragma once

#include "companion/component/behavior/KineticWeapon/KineticUseMotion.h"

#include <utility>

class ActorSkeletalAnimationPlayer;
class BoneOrientation;
class RenderParams;

namespace companion {

class KineticBonePoseContext final {
public:
    KineticBonePoseContext(ActorSkeletalAnimationPlayer const& animation, RenderParams& params);
    ~KineticBonePoseContext();

    KineticBonePoseContext(KineticBonePoseContext const&)            = delete;
    KineticBonePoseContext& operator=(KineticBonePoseContext const&) = delete;

    template <class Animate>
    static void animate(RenderParams& params, BoneOrientation& bone, float weight, Animate&& native) {
        std::forward<Animate>(native)();
        if (mCurrent) mCurrent->apply(params, bone, weight);
    }

private:
    void apply(RenderParams& params, BoneOrientation& bone, float weight) const;

    RenderParams*           mParams;
    std::optional<float>    mForward;
    KineticBonePoseContext* mPrevious;

    static thread_local KineticBonePoseContext* mCurrent;
};

} // namespace companion
