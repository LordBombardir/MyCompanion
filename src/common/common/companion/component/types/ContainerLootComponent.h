#pragma once

#include "companion/component/ItemComponent.h"

#include <string>

namespace companion {

struct ContainerLoot {
    std::string mLootTable;
    int         mSeed = 0;

    MYCOMPANION_NDAPI CompoundTagVariant toNbt() const;
};

/**
 * @brief Deferred container loot component `minecraft:container_loot`.
 *
 * @details Writes native `LootTable` and `LootTableSeed`. The receiving Bedrock container
 * resolves its loot when opened through the existing game implementation. No BlockActor is created.
 *
 * ### Supported parameters:
 * - `loot_table` (string, required): Bedrock loot-table path or an ID adapted to that path.
 *   `minecraft:chests/desert_pyramid` and `chests/desert_pyramid` both select
 *   `loot_tables/chests/desert_pyramid.json`. Other namespaces become a directory below loot_tables.
 * - `seed` (integer, default 0): A signed 32-bit Bedrock loot seed; zero retains native random seeding.
 *
 * ### Bedrock adaptation:
 * - The loot table must exist in the active Bedrock behavior packs.
 * - Only existing loot-capable containers resolve this component after placement.
 * - Java 64-bit seeds outside the native signed 32-bit range are rejected instead of truncated.
 *
 * ### Command examples:
 * @code
 * /give @s chest[container_loot={loot_table:"chests/desert_pyramid",seed:17}]
 * @endcode
 */
class ContainerLootComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "container_loot";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    MYCOMPANION_API void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override;
    MYCOMPANION_API void remove(ItemStackBase& stack) const override;

    MYCOMPANION_NDAPI std::optional<CompoundTagVariant> readValue(ItemStackBase const& stack) const override;
    MYCOMPANION_NDAPI bool matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const override;
    MYCOMPANION_NDAPI static std::optional<ContainerLoot> get(ItemStackBase const& stack);
};

} // namespace companion
