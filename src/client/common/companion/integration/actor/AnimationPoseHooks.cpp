
#include "companion/component/behavior/Consumable/ConsumablePoseContext.h"
#include "companion/component/behavior/InteractAnimation/InteractAttackPose.h"
#include "companion/component/behavior/InteractAnimation/InteractBonePoseContext.h"
#include "companion/component/behavior/InteractAnimation/InteractPoseContext.h"
#include "companion/component/behavior/KineticWeapon/KineticBonePoseContext.h"
#include "companion/component/behavior/KineticWeapon/KineticPoseContext.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/animation/ActorAnimationControllerPlayer.h>
#include <mc/world/actor/animation/ActorAnimationControllerStatePlayer.h>
#include <mc/world/actor/animation/ActorSkeletalAnimationPlayer.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    ControllerPoseComponentsHook,
    ll::memory::HookPriority::Normal,
    ActorAnimationControllerPlayer,
    &ActorAnimationControllerPlayer::$applyToPose,
    void,
    ApplyAnimationContext const&                                              context,
    RenderParams&                                                             params,
    std::unordered_map<SkeletalHierarchyIndex, std::vector<BoneOrientation>>& bones,
    float                                                                     weight
) {
    ConsumablePoseContext const consumptionRoot(InteractPoseContext::rootParams(params));
    ConsumablePoseContext const consumption(params);
    InteractPoseContext const   interactionRoot(InteractPoseContext::rootParams(params));
    InteractPoseContext const   interaction(params);
    KineticPoseContext const    kineticRoot(InteractPoseContext::rootParams(params));
    KineticPoseContext const    kinetic(params);

    origin(context, params, bones, weight);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ControllerStatePoseComponentsHook,
    ll::memory::HookPriority::Normal,
    ActorAnimationControllerStatePlayer,
    &ActorAnimationControllerStatePlayer::$applyToPose,
    void,
    ApplyAnimationContext const&                                              context,
    RenderParams&                                                             params,
    std::unordered_map<SkeletalHierarchyIndex, std::vector<BoneOrientation>>& bones,
    float                                                                     weight
) {
    ConsumablePoseContext const consumptionRoot(InteractPoseContext::rootParams(params));
    ConsumablePoseContext const consumption(params);
    InteractPoseContext const   interactionRoot(InteractPoseContext::rootParams(params));
    InteractPoseContext const   interaction(params);
    KineticPoseContext const    kineticRoot(InteractPoseContext::rootParams(params));
    KineticPoseContext const    kinetic(params);

    origin(context, params, bones, weight);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    SkeletalPoseComponentsHook,
    ll::memory::HookPriority::Normal,
    ActorSkeletalAnimationPlayer,
    &ActorSkeletalAnimationPlayer::$applyToPose,
    void,
    ApplyAnimationContext const&                                              context,
    RenderParams&                                                             params,
    std::unordered_map<SkeletalHierarchyIndex, std::vector<BoneOrientation>>& bones,
    float                                                                     weight
) {
    auto const hand = InteractAttackPose::usesOffhandStab(*this, params) ? HandSlot::Offhand : HandSlot::Mainhand;

    ConsumablePoseContext const   consumptionRoot(InteractPoseContext::rootParams(params));
    ConsumablePoseContext const   consumption(params);
    InteractPoseContext const     interactionRoot(InteractPoseContext::rootParams(params), hand);
    InteractPoseContext const     interaction(params, hand);
    KineticPoseContext const      kineticRoot(InteractPoseContext::rootParams(params));
    KineticPoseContext const      kinetic(params);
    InteractBonePoseContext const channels(*this, params, bones);
    KineticBonePoseContext const  charge(*this, params);

    if (!InteractAttackPose::applyOverride(*this, context, params, bones, weight)) {
        origin(context, params, bones, weight);
    }
}

} // namespace companion
