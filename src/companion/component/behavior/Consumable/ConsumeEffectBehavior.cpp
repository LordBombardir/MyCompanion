#include "companion/component/behavior/Consumable/ConsumeEffectBehavior.h"
#include "companion/component/behavior/Consumable/ConsumableSoundBehavior.h"

#include <ll/api/memory/Signature.h>
#include <mc/deps/core/math/Vec3.h>
#include <mc/util/Random.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/effect/MobEffectInstance.h>
#include <mc/world/level/Level.h>

#include <type_traits>

namespace companion {
namespace {

void teleportRandomly(Actor& actor, float radius) {
    using namespace ll::memory_literals;
    using Teleport = void (*)(Actor&, Vec3 const&);
    // TODO: Request MCAPI for Actor::chorusFruitTeleport.
    static auto const teleport = reinterpret_cast<Teleport>(
        "41 57 41 56 56 57 55 53 48 81 EC B8 00 00 00 44 0F 29 9C 24 A0 00 00 00 44 0F 29 94 24 90 00 00 00 44 0F 29 8C 24 80 00 00 00 44 0F 29 44 24 70 0F 29 7C 24 60 0F 29 74 24 50 48 89 D7"_sig
            .resolve()
    );
    if (teleport) teleport(actor, Vec3{radius, radius, radius});
}

} // namespace

void ConsumeEffectBehavior::apply(Actor& actor, std::span<ConsumeEffect const> effects) {
    if (actor.isClientSide()) return;

    for (auto const& effect : effects) {
        std::visit(
            [&](auto const& value) {
                using T = std::decay_t<decltype(value)>;
                if constexpr (std::is_same_v<T, ApplyStatusEffects>) {
                    // One probability draw governs the whole group, rather than each status effect.
                    if (value.mProbability <= 0.0f) return;
                    if (value.mProbability < 1.0f && actor.getRandom().nextFloat() >= value.mProbability) return;
                    for (auto const& status : value.mEffects) {
                        MobEffectInstance instance(static_cast<uint>(status.mId), EffectDuration{status.mDuration});
                        instance.mAmplifier                       = status.mAmplifier;
                        instance.mAmbient                         = status.mAmbient;
                        instance.mEffectVisible                   = status.mShowParticles;
                        instance.mDisplayOnScreenTextureAnimation = status.mShowIcon;
                        actor.addEffect(instance);
                    }
                } else if constexpr (std::is_same_v<T, RemoveStatusEffects>) {
                    for (auto status : value.mEffects) actor.removeEffect(static_cast<int>(status));
                } else if constexpr (std::is_same_v<T, ClearStatusEffects>) {
                    actor.removeAllEffects();
                } else if constexpr (std::is_same_v<T, TeleportRandomly>) {
                    // Native chorusFruitTeleport samples [-radius, radius] and validates the landing position.
                    teleportRandomly(actor, value.mDiameter * 0.5f);
                } else if constexpr (std::is_same_v<T, PlayConsumeSound>) {
                    ConsumableSoundBehavior::play(actor, value.mSound, actor.getPosition());
                }
            },
            effect.mValue
        );
    }
}

} // namespace companion
