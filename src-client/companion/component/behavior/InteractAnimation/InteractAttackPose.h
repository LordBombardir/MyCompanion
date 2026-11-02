#pragma once

#include <mc/world/actor/SkeletalHierarchyIndex.h>

#include <unordered_map>
#include <vector>

class ActorSkeletalAnimationPlayer;
class ApplyAnimationContext;
class BoneOrientation;
class RenderParams;

namespace companion {

class InteractAttackPose final {
public:
    using Bones = std::unordered_map<SkeletalHierarchyIndex, std::vector<BoneOrientation>>;

    [[nodiscard]] static bool usesOffhandStab(ActorSkeletalAnimationPlayer const& animation, RenderParams& params);

    [[nodiscard]] static bool applyOverride(
        ActorSkeletalAnimationPlayer& animation,
        ApplyAnimationContext const&  context,
        RenderParams&                 params,
        Bones&                        bones,
        float                         weight
    );
};

} // namespace companion
