#pragma once

#include "companion/component/ItemComponent.h"

#include <mc/deps/shared_types/legacy/actor/ActorDamageCause.h>

class ActorDamageSource;

namespace companion {

struct DamageResistance {
    enum class Group { Fire, Explosion, Projectile, Fall, Drowning, Freezing, Lightning, Cause };

    Group                                 mGroup = Group::Fire;
    SharedTypes::Legacy::ActorDamageCause mCause = SharedTypes::Legacy::ActorDamageCause::None;

    MYCOMPANION_NDAPI bool matches(ActorDamageSource const& source) const;

    MYCOMPANION_NDAPI CompoundTagVariant toNbt() const;
};

/**
 * @brief Item damage immunity component `minecraft:damage_resistant`.
 *
 * @details Protects dropped item entities from matching damage and prevents matching durability
 * damage to equipped armor. It does not grant immunity to the wearer.
 *
 * ### Supported parameters:
 * - `types` (string, required): A supported damage group prefixed with #.
 *   Groups: #minecraft:is_fire, #minecraft:is_explosion, #minecraft:is_projectile,
 *   #minecraft:is_fall, #minecraft:is_drowning, #minecraft:is_freezing, #minecraft:is_lightning.
 * - `#bedrock:<cause>` selects a single native damage cause, such as #bedrock:magic.
 *
 * ### Bedrock adaptation:
 * - Bedrock has no Java damage-type tag registry. The groups above map to native damage causes;
 *   fire and fall also honor the source's native classification. Unknown groups are rejected.
 * - Existing native item immunities and ordinary durability loss from use remain in effect.
 *
 * ### Command examples:
 * @code
 * /give @s cake[damage_resistant={types:"#minecraft:is_fire"}]
 * /give @s diamond_chestplate[damage_resistant={types:"#minecraft:is_explosion"}]
 * @endcode
 */
class DamageResistantComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "damage_resistant";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant>       normalize(CompoundTagVariant const& raw) const override;
    MYCOMPANION_NDAPI static std::optional<DamageResistance> get(ItemStackBase const& stack);
};

} // namespace companion
