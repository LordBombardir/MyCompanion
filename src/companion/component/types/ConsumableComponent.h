#pragma once

#include "companion/component/ItemComponent.h"
#include "companion/component/structs/ConsumeEffect.h"

#include <mc/deps/shared_types/legacy/item/UseAnimation.h>

namespace companion {

enum class ConsumeAnimation {
    None,
    Eat,
    Drink,
    Block,
    Bow,
    Spear,
    Crossbow,
    Spyglass,
    TootHorn,
    Brush,
    Bundle,
    Trident
};

struct Consumable {
    float                      mConsumeSeconds = 1.6f;
    ConsumeAnimation           mAnimation      = ConsumeAnimation::Eat;
    SoundEvent                 mSound{SharedTypes::Legacy::LevelSoundEvent::Eat};
    bool                       mHasConsumeParticles = true;
    std::vector<ConsumeEffect> mOnConsumeEffects;

    [[nodiscard]] int                               durationTicks() const;
    [[nodiscard]] SharedTypes::Legacy::UseAnimation nativeAnimation() const;
    [[nodiscard]] CompoundTag                       toNbt() const;
    [[nodiscard]] static ll::Expected<Consumable>   parse(CompoundTagVariant const& raw);
};

/**
 * @brief Consumption configuration component `minecraft:consumable`.
 *
 * @details Describes per-stack consumption timing, presentation and completion effects.
 * Food statistics are supplied by minecraft:food. Completion effects run on the server.
 *
 * ### Supported parameters:
 * - `consume_seconds` (finite non-negative float, optional): Defaults to 1.6; duration is floor(seconds * 20).
 *   Duration must fit Bedrock's signed 32-bit tick timer. Zero ticks means instant consumption.
 * - `animation` (string, optional): none, eat, drink, block, bow, spear, crossbow, spyglass,
 *   toot_horn, brush, bundle or trident. Defaults to eat.
 * - `sound` (sound event, optional): A string or {sound_id:string,range:float}; defaults to native eat.
 *   range is optional, finite and non-negative; zero is silent.
 * - `has_consume_particles` (bool, optional): Defaults to true.
 * - `on_consume_effects` (list, optional): apply_effects, remove_effects, clear_all_effects,
 *   teleport_randomly or play_sound. Effects execute on the server.
 *
 * ### Bedrock adaptation:
 * - Block placement and existing item interactions retain their native priority. Charging weapons
 *   and publisher_on_use callbacks retain their native lifecycle instead of becoming fallback food.
 * - trident uses the native spear animation; bundle has no Bedrock animation and maps to none.
 *   Pose overrides change presentation, not weapon attacks or blocking mechanics.
 * - The client mod supplies custom first/third-person poses. Other modded observers receive a
 *   server-authoritative use timer; clients never request consumption or apply effects through this channel.
 * - Effect IDs resolve to Bedrock's status effects; unsupported Java effects/tags/hidden chains are rejected.
 * - Teleports use native chorus-fruit landing checks and particles. directional_particles is unavailable.
 * - Explicit sound ranges are filtered on the server. Contextual native sound events retain entity
 *   sound selection through the mod's ranged-sound channel. Unmodified clients receive native attenuation.
 * - Fox shareables classify stacks with both food and consumable as minecraft:is_food, retaining
 *   native pickup priorities and limits. Carried food retains the native AI delay and chewing time;
 *   consume_seconds and animation configure player use.
 *
 * ### Command examples:
 * @code
 * /give @s gold_ingot[consumable={consume_seconds:3,on_consume_effects:[{type:"minecraft:clear_all_effects"}]}]
 * @endcode
 */
class ConsumableComponent final : public ItemComponent {
public:
    static constexpr std::string_view kId = "consumable";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;
    [[nodiscard]] static std::optional<Consumable> get(ItemStackBase const& stack);
};

} // namespace companion
