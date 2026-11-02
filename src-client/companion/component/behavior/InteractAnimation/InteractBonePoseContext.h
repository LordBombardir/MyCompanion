#pragma once

#include <mc/deps/core/math/Vec3.h>
#include <mc/world/actor/SkeletalHierarchyIndex.h>
#include <mc/world/actor/animation/BoneTransformType.h>

#include <unordered_map>
#include <utility>
#include <vector>

class ActorSkeletalAnimationPlayer;
class BoneOrientation;
class RenderParams;

namespace companion {

class InteractBonePoseContext final {
public:
    using Bones = std::unordered_map<SkeletalHierarchyIndex, std::vector<BoneOrientation>>;

    InteractBonePoseContext(ActorSkeletalAnimationPlayer const& animation, RenderParams& params, Bones& bones);
    ~InteractBonePoseContext();

    InteractBonePoseContext(InteractBonePoseContext const&)            = delete;
    InteractBonePoseContext& operator=(InteractBonePoseContext const&) = delete;

    template <class Animate>
    static void animate(RenderParams& params, BoneOrientation& source, BoneTransformType type, Animate&& native) {
        if (!mCurrent || !mCurrent->mEnabled) {
            std::forward<Animate>(native)(source);
            return;
        }

        Channel channel(params, source, type);
        std::forward<Animate>(native)(channel.target());
        channel.finish();
    }

private:
    class Channel final {
    public:
        Channel(RenderParams& params, BoneOrientation& source, BoneTransformType type);
        ~Channel();

        Channel(Channel const&)            = delete;
        Channel& operator=(Channel const&) = delete;

        [[nodiscard]] BoneOrientation& target() const { return *mTarget; }
        void                           finish();

    private:
        BoneOrientation*  mTarget;
        BoneTransformType mType;
        Vec3              mSaved{0.0f, 0.0f, 0.0f};
        Vec3              mReflection{1.0f, 1.0f, 1.0f};
        bool              mMirror   = false;
        bool              mFinished = false;
        Channel*          mPrevious;

        static thread_local Channel* mCurrent;
    };

    [[nodiscard]] BoneOrientation* target(RenderParams& params, BoneOrientation& source) const;
    [[nodiscard]] Vec3             reflection(BoneOrientation const& source, BoneTransformType type) const;

    RenderParams*            mParams;
    Bones*                   mBones;
    bool                     mEnabled = false;
    bool                     mStab    = false;
    InteractBonePoseContext* mPrevious;

    static thread_local InteractBonePoseContext* mCurrent;
};

} // namespace companion
