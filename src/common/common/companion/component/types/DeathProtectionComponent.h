#pragma once

#include "companion/component/ItemComponent.h"
#include "companion/component/structs/ConsumeEffect.h"

#include <vector>

namespace companion {

struct DeathProtection {
    std::vector<ConsumeEffect> mDeathEffects;

    MYCOMPANION_NDAPI CompoundTag                          toNbt() const;
    MYCOMPANION_NDAPI static ll::Expected<DeathProtection> parse(CompoundTagVariant const& raw);
};

/**
 * @brief Death protection component `minecraft:death_protection`.
 *
 * @details Consumes one held item on otherwise lethal damage and restores one health point.
 * The configured effects replace the ordinary totem's effects, including when the list is empty.
 *
 * ### Supported parameters:
 * - `death_effects` (list, optional): Ordered consume effects; defaults to an empty list.
 *   Supports apply_effects, remove_effects, clear_all_effects, teleport_randomly and play_sound.
 *
 * ### Bedrock adaptation:
 * - Uses Bedrock's lethal-health check for players and mobs, with offhand preferred to main hand.
 * - Void and self_destruct damage retain Bedrock's bypass of totem protection.
 * - Health changes, item consumption and configured effects are authoritative on the server.
 * - Resets fall distance and uses Bedrock's totem activation visuals and sound.
 * - Status IDs, teleport validation and sounds follow the shared Bedrock consume-effect adapter.
 * - Removing this component restores normal behavior, including the vanilla totem's own effects.
 *
 * ### Command examples:
 * @code
 * /give @s nether_star[death_protection={death_effects:[{type:"minecraft:clear_all_effects"}]}]
 * /give @s emerald[death_protection={}]
 * @endcode
 */
class DeathProtectionComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "death_protection";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant>      normalize(CompoundTagVariant const& raw) const override;
    MYCOMPANION_NDAPI static std::optional<DeathProtection> get(ItemStackBase const& stack);
};

} // namespace companion
