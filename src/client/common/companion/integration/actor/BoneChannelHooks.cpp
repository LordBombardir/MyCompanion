
#include "companion/component/behavior/InteractAnimation/InteractBonePoseContext.h"
#include "companion/component/behavior/KineticWeapon/KineticBonePoseContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/animation/BoneAnimationChannel.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ComponentsBoneChannelHook,
    ll::memory::HookPriority::Normal,
    BoneAnimationChannel,
    &BoneAnimationChannel::animate,
    void,
    RenderParams&               params,
    BoneOrientation&            bone,
    float                       weight,
    BoneAnimationChannelPlayer* player
) {
    InteractBonePoseContext::animate(params, bone, mBoneTransformType, [&](BoneOrientation& destination) {
        if (mBoneTransformType == BoneTransformType::Position) {
            KineticBonePoseContext::animate(params, destination, weight, [&] {
                origin(params, destination, weight, player);
            });
        } else origin(params, destination, weight, player);
    });
}

} // namespace companion
