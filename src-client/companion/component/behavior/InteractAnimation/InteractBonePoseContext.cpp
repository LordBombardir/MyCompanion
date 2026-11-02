#include "companion/component/behavior/InteractAnimation/InteractBonePoseContext.h"

#include "companion/component/behavior/InteractAnimation/InteractPoseContext.h"
#include "companion/component/behavior/InteractAnimation/InteractSwingOperation.h"

#include <mc/world/actor/Mob.h>
#include <mc/world/actor/RenderParams.h>
#include <mc/world/actor/animation/ActorAnimationInfo.h>
#include <mc/world/actor/animation/ActorSkeletalAnimationPlayer.h>
#include <mc/world/actor/animation/BoneOrientation.h>

#include <algorithm>
#include <array>
#include <string_view>

namespace companion {

namespace {

constexpr std::array<std::string_view, 4> kWhackAnimations{
    "animation.player.attack.positions",
    "animation.player.attack.rotations",
    "animation.player.first_person.attack_rotation",
    "animation.player.first_person.attack_rotation_item",
};

std::string_view opposite(std::string_view name) {
    if (name == "rightarm") return "leftarm";
    if (name == "leftarm") return "rightarm";
    if (name == "rightitem") return "leftitem";
    if (name == "leftitem") return "rightitem";
    if (name == "body" || name == "head") return name;
    return {};
}

Vec3& value(BoneOrientation& bone, BoneTransformType type) {
    BoneOrientationTransform& transform = bone.mTransform;
    return transform.mData[static_cast<int>(type)];
}

void mirror(Vec3& vector, Vec3 const& reflection) {
    vector.x *= reflection.x;
    vector.y *= reflection.y;
    vector.z *= reflection.z;
}

} // namespace

thread_local InteractBonePoseContext*          InteractBonePoseContext::mCurrent          = nullptr;
thread_local InteractBonePoseContext::Channel* InteractBonePoseContext::Channel::mCurrent = nullptr;

InteractBonePoseContext::InteractBonePoseContext(
    ActorSkeletalAnimationPlayer const& animation,
    RenderParams&                       params,
    Bones&                              bones
)
: mParams(&params),
  mBones(&bones),
  mPrevious(mCurrent) {
    // Every skeletal animation is a barrier, including an unrelated nested one.
    mCurrent = this;

    Actor* actor = params.mActor;
    if (!actor || !actor->isPlayer()) return;

    try {
        auto const state = InteractSwingOperation::state(static_cast<Mob const&>(*actor));
        if (!state || state->mHand != HandSlot::Offhand) return;

        ActorSkeletalAnimationPtr const& data = animation.mAnimationData;

        std::shared_ptr<ActorAnimationInfo> const& info = data.mActorAnimationInfoPtr;
        if (!info) return;

        HashedString const& name = info->mName;
        if (state->mAnimation.mType == InteractAnimationType::Whack) {
            mEnabled =
                std::find(kWhackAnimations.begin(), kWhackAnimations.end(), name.getString()) != kWhackAnimations.end();
        } else if (
            state->mAnimation.mType == InteractAnimationType::Stab
            && name.getString() == "animation.player.melee_spear_attack"
            && InteractPoseContext::hasStabInputs(params, HandSlot::Offhand)
        ) {
            mStab    = true;
            mEnabled = true;
        }
    } catch (...) {
        mEnabled = false;
    }
}

InteractBonePoseContext::~InteractBonePoseContext() { mCurrent = mPrevious; }

BoneOrientation* InteractBonePoseContext::target(RenderParams& params, BoneOrientation& source) const {
    if (!mEnabled || mParams != &params || source.mRotationRelativeMode != BoneAnimationRelativeMode::Parent)
        return nullptr;

    HashedString const& sourceName  = source.mName;
    auto const          destination = opposite(sourceName.getString());
    if (destination.empty()) return nullptr;

    for (auto& [hierarchy, bones] : *mBones) {
        auto const member = std::find_if(bones.begin(), bones.end(), [&](auto& bone) { return &bone == &source; });
        if (member == bones.end()) continue;

        auto const found = std::find_if(bones.begin(), bones.end(), [&](auto& bone) {
            HashedString const& name = bone.mName;
            return name.getString() == destination && bone.mRotationRelativeMode == BoneAnimationRelativeMode::Parent;
        });

        return found == bones.end() ? nullptr : &*found;
    }

    return nullptr;
}

Vec3 InteractBonePoseContext::reflection(BoneOrientation const& source, BoneTransformType type) const {
    if (type == BoneTransformType::Position) return Vec3{-1.0f, 1.0f, 1.0f};
    if (type != BoneTransformType::Rotation) return Vec3{1.0f, 1.0f, 1.0f};

    HashedString const& name = source.mName;
    if (mStab) {
        // Native stab aims the arm at target_y_rotation - attack_body_rot_y.
        // Preserve both yaw values so body + arm still point at the target;
        // mirror the local item orientation and lateral offset independently.
        if (name.getString() == "body" || name.getString() == "head") return Vec3{1.0f, 1.0f, 1.0f};
        if (name.getString() == "rightarm" || name.getString() == "leftarm") return Vec3{1.0f, 1.0f, -1.0f};
    }

    return Vec3{1.0f, -1.0f, -1.0f};
}

InteractBonePoseContext::Channel::Channel(RenderParams& params, BoneOrientation& source, BoneTransformType type)
: mTarget(&source),
  mType(type),
  mPrevious(mCurrent) {
    mCurrent = this;
    if (type != BoneTransformType::Position && type != BoneTransformType::Rotation && type != BoneTransformType::Scale)
        return;

    auto* scope       = InteractBonePoseContext::mCurrent;
    auto* destination = scope ? scope->target(params, source) : nullptr;
    if (!destination) return;

    mTarget = destination;
    for (auto* channel = mPrevious; channel; channel = channel->mPrevious) {
        if (channel->mMirror && channel->mTarget == mTarget && channel->mType == type) return;
    }

    // Reflect the input as well as the output: Molang's `this`, nonlinear
    // expressions and native blending must see the correct starting value.
    mSaved      = value(*mTarget, mType);
    mReflection = scope->reflection(source, type);
    mMirror     = true;
    mirror(value(*mTarget, mType), mReflection);
}

InteractBonePoseContext::Channel::~Channel() {
    if (mMirror && !mFinished) value(*mTarget, mType) = mSaved;
    mCurrent = mPrevious;
}

void InteractBonePoseContext::Channel::finish() {
    if (mMirror) mirror(value(*mTarget, mType), mReflection);
    mFinished = true;
}

} // namespace companion
