#include "companion/integration/actor/AnimationPoseHooks.h"

#include "companion/component/behavior/Consumable/ConsumablePoseContext.h"
#include "companion/component/behavior/InteractAnimation/InteractAttackPose.h"
#include "companion/component/behavior/InteractAnimation/InteractBonePoseContext.h"
#include "companion/component/behavior/InteractAnimation/InteractPoseContext.h"
#include "companion/component/behavior/KineticWeapon/KineticBonePoseContext.h"
#include "companion/component/behavior/KineticWeapon/KineticPoseContext.h"
#include "companion/runtime/SignatureHooks.h"

#include <array>
#include <ll/api/memory/Hook.h>
#include <mc/world/actor/animation/ActorAnimationControllerPlayer.h>
#include <mc/world/actor/animation/ActorAnimationControllerStatePlayer.h>
#include <mc/world/actor/animation/ActorSkeletalAnimationPlayer.h>

namespace companion {

namespace {
void* sControllerPoseTarget = nullptr;
void* sStatePoseTarget      = nullptr;
} // namespace

LL_STATIC_HOOK(
    ControllerPoseComponentsHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sControllerPoseTarget),
    void,
    ActorAnimationControllerPlayer&                                           player,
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

    origin(player, context, params, bones, weight);
}

LL_STATIC_HOOK(
    ControllerStatePoseComponentsHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sStatePoseTarget),
    void,
    ActorAnimationControllerStatePlayer&                                      player,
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

    origin(player, context, params, bones, weight);
}

namespace {
using namespace ll::memory_literals;
// TODO: Request MCAPI for the animation controller and controller-state pose methods.
constexpr std::array kHooks{
    SignatureHook::bind<ControllerPoseComponentsHook>(
        "ActorAnimationControllerPlayer::applyToPose",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC F8 01 00 00 48 8D AC 24 80 00 00 00 44 0F 29 9D 60 01 00 00 44 0F 29 95 50 01 00 00 44 0F 29 8D 40 01 00 00 44 0F 29 85 30 01 00 00 0F 29 BD 20 01 00 00 0F 29 B5 10 01 00 00 48 C7 85 08 01 00 00 FE FF FF FF 4D 89 C5"_sig,
        sControllerPoseTarget
    ),
    SignatureHook::bind<ControllerStatePoseComponentsHook>(
        "ActorAnimationControllerStatePlayer::applyToPose",
        "41 57 41 56 41 55 41 54 56 57 55 53 48 81 EC 98 00 00 00 44 0F 29 8C 24 80 00 00 00 44 0F 29 44 24 70 0F 29 7C 24 60 0F 29 74 24 50 4C 89 CE 4C 89 C7 48 89 D3 49 89 CE"_sig,
        sStatePoseTarget
    ),
};
} // namespace

ll::Expected<> registerAnimationPoseHooks() { return installSignatureHooks(kHooks); }

void unregisterAnimationPoseHooks() { (void)removeSignatureHooks(kHooks); }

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
