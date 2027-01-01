#pragma once

#include "companion/api/Export.h"
#include "companion/component/structs/SoundEvent.h"
#include "companion/component/structs/StatusEffect.h"

#include <variant>
#include <vector>

namespace companion {

struct ApplyStatusEffects {
    std::vector<StatusEffect> mEffects;
    float                     mProbability = 1.0f;
};

struct RemoveStatusEffects {
    std::vector<MobEffectIds> mEffects;
};

struct ClearStatusEffects {};

struct TeleportRandomly {
    static constexpr float MaxDiameter = 2147483520.0f;
    float                  mDiameter   = 16.0f;
};

struct PlayConsumeSound {
    SoundEvent mSound;
};

/**
 * @brief Typed consume effect shared by consumable and death protection.
 *
 * @details Supports apply_effects, remove_effects, clear_all_effects, teleport_randomly and play_sound.
 * Effect registry tags and hidden effect chains are Java data-pack features and are rejected.
 * Teleportation uses Bedrock's chorus-fruit rules and particles, with a diameter up to 2147483520
 * to keep native block coordinates representable. directional_particles is unsupported.
 * Sounds accept a string or {sound_id:string}; Bedrock event range overrides are unsupported.
 */
struct ConsumeEffect {
    using Value =
        std::variant<ApplyStatusEffects, RemoveStatusEffects, ClearStatusEffects, TeleportRandomly, PlayConsumeSound>;
    Value mValue;

    MYCOMPANION_NDAPI CompoundTag                        toNbt() const;
    MYCOMPANION_NDAPI static ll::Expected<ConsumeEffect> parse(CompoundTagVariant const& raw);
};

} // namespace companion
