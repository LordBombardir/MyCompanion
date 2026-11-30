#include "companion/component/behavior/KineticWeapon/KineticBonePoseContext.h"
#include "companion/interop/ActorFrameAlpha.h"

#include "companion/component/behavior/KineticWeapon/KineticAnimationState.h"

#include <mc/client/renderer/BaseActorRenderContext.h>
#include <mc/world/actor/RenderParams.h>
#include <mc/world/actor/animation/ActorAnimationInfo.h>
#include <mc/world/actor/animation/ActorSkeletalAnimationPlayer.h>
#include <mc/world/actor/animation/BoneOrientation.h>
#include <mc/world/actor/animation/BoneTransformType.h>

#include <cmath>
#include <limits>

namespace companion {

thread_local KineticBonePoseContext* KineticBonePoseContext::mCurrent = nullptr;

KineticBonePoseContext::KineticBonePoseContext(ActorSkeletalAnimationPlayer const& animation, RenderParams& params)
: mParams(&params),
  mPrevious(mCurrent) {
    mCurrent = this;
    try {
        if (!params.mActor) return;

        ActorSkeletalAnimationPtr const& data = animation.mAnimationData;

        std::shared_ptr<ActorAnimationInfo> const& info = data.mActorAnimationInfoPtr;
        if (!info) return;

        HashedString const& name = info->mName;
        if (name.getString() != "animation.humanoid.melee_spear_use") return;

        auto const* context = params.mBaseActorRenderContext;
        float const alpha   = context ? actorFrameAlpha(*context, *params.mActor) : 0.0f;

        auto const motion = KineticAnimationState::motion(*params.mActor, params.mItemStackBasePtr, alpha);
        if (motion) mForward = motion->mForwardOffset;
    } catch (...) {
        mForward.reset();
    }
}

KineticBonePoseContext::~KineticBonePoseContext() { mCurrent = mPrevious; }

void KineticBonePoseContext::apply(RenderParams& params, BoneOrientation& bone, float weight) const {
    if (mParams != &params || !mForward || !std::isfinite(weight)
        || bone.mRotationRelativeMode != BoneAnimationRelativeMode::Parent) {
        return;
    }

    HashedString const& name = bone.mName;
    if (name.getString() != "rightitem") return;

    BoneOrientationTransform& transform = bone.mTransform;

    Vec3& position = transform.mData[static_cast<int>(BoneTransformType::Position)];

    // Third-person bones use pixels (16 per block), independently of the
    // first-person spear controller's Java-to-Bedrock conversion factor of 40.
    double const z = static_cast<double>(position.z) - static_cast<double>(*mForward) * 16.0 * weight;
    if (std::isfinite(z) && std::abs(z) <= std::numeric_limits<float>::max()) {
        position.z = static_cast<float>(z);
    }
}

} // namespace companion
