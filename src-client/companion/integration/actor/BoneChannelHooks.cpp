#include "companion/integration/actor/AnimationPoseHooks.h"

#include "companion/component/behavior/InteractAnimation/InteractBonePoseContext.h"
#include "companion/component/behavior/KineticWeapon/KineticBonePoseContext.h"
#include "companion/runtime/SignatureHooks.h"

#include <array>
#include <ll/api/memory/Hook.h>
#include <mc/world/actor/animation/BoneAnimationChannel.h>

namespace companion {

namespace {
void* sBoneChannelTarget = nullptr;
} // namespace

LL_STATIC_HOOK(
    ComponentsBoneChannelHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sBoneChannelTarget),
    void,
    BoneAnimationChannel const& channel,
    RenderParams&               params,
    BoneOrientation&            bone,
    float                       weight,
    BoneAnimationChannelPlayer* player
) {
    InteractBonePoseContext::animate(params, bone, channel.mBoneTransformType, [&](BoneOrientation& destination) {
        if (channel.mBoneTransformType == BoneTransformType::Position) {
            KineticBonePoseContext::animate(params, destination, weight, [&] {
                origin(channel, params, destination, weight, player);
            });
        } else origin(channel, params, destination, weight, player);
    });
}

namespace {
using namespace ll::memory_literals;
// TODO: Request MCAPI for BoneAnimationChannel::animate.
constexpr std::array kHooks{SignatureHook::bind<ComponentsBoneChannelHook>(
    "BoneAnimationChannel::animate",
    "41 57 41 56 56 57 55 53 48 81 EC A8 00 00 00 44 0F 29 A4 24 90 00 00 00 44 0F 29 9C 24 80 00 00 00 44 0F 29 54 24 70 44 0F 29 4C 24 60 44 0F 29 44 24 50 0F 29 7C 24 40 0F 29 74 24 30 0F 28 F3"_sig,
    sBoneChannelTarget
)};
} // namespace

ll::Expected<> registerBoneChannelHook() { return installSignatureHooks(kHooks); }

void unregisterBoneChannelHook() { (void)removeSignatureHooks(kHooks); }

} // namespace companion
