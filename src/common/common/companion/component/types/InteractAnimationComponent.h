#pragma once

#include "companion/component/ItemComponent.h"
#include "companion/component/structs/InteractAnimation.h"

namespace companion {

/**
 * @brief Interaction swing animation component `minecraft:interact_animation`.
 *
 * @details Describes the hand animation played when the item is used to interact.
 * The value belongs to an individual stack and does not modify its shared Item definition.
 *
 * ### Supported parameters:
 * - `type` (string, optional): `whack`, `stab` or `none`; defaults to `whack`.
 * - `duration` (int, optional): Positive duration in game ticks; defaults to 6.
 *
 * ### Bedrock adaptation:
 * - Durations use Bedrock's 20 game ticks per second and signed 32-bit tick counters.
 * - Applies to building, interacting, using and throwing items, for either hand.
 *   Mining, attacks, dropping items and unrelated actor events retain their native swings.
 * - Haste/Conduit Power and Mining Fatigue modify the duration with Bedrock precedence.
 *   An accepted swing retains its own snapshot when equipment changes.
 * - First-person item motion and skeletal poses use the selected hand. Modded peers
 *   negotiate server-authoritative snapshots; other observers receive native swing packets.
 *   Accurate offhand/type/duration rendering requires the mod on both client and server.
 * - Native engine rendering and dedicated-server behavior still require in-game validation.
 *
 * ### Command examples:
 * @code
 * /give @s stick[interact_animation={type:"stab",duration:10}]
 * /give @s emerald[interact_animation={type:"none"}]
 * @endcode
 */
class InteractAnimationComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "interact_animation";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant>        normalize(CompoundTagVariant const& raw) const override;
    MYCOMPANION_NDAPI static std::optional<InteractAnimation> get(ItemStackBase const& stack);
};

} // namespace companion
