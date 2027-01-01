#include "companion/component/behavior/Consumable/ConsumeEffectBehavior.h"
#include "companion/component/behavior/Consumable/ConsumableSoundBehavior.h"

#include <mc/deps/core/math/Vec3.h>
#include <mc/util/Random.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/effect/MobEffectInstance.h>
#include <mc/world/level/Level.h>

#include <type_traits>

namespace companion {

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
                    float const radius = value.mDiameter * 0.5f;
                    actor.chorusFruitTeleport(Vec3{radius, radius, radius});
                } else if constexpr (std::is_same_v<T, PlayConsumeSound>) {
                    ConsumableSoundBehavior::play(actor, value.mSound, actor.getPosition());
                }
            },
            effect.mValue
        );
    }
}

} // namespace companion
