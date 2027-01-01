#pragma once

#include "companion/component/ItemComponent.h"
#include "companion/component/structs/EntityData.h"

namespace companion {

/**
 * @brief Entity creation data component `minecraft:entity_data`.
 *
 * @details Describes the target entity and additional NBT to apply when an item creates it.
 * The item stores an isolated description, copied for the duration of its use.
 *
 * ### Supported parameters:
 * - `id` (string, required): Entity identifier; a missing namespace becomes minecraft:.
 * - `<any field>` (NBT, optional): Additional entity data, preserving native NBT types.
 *
 * ### Bedrock adaptation:
 * - Entity fields use Bedrock's entity NBT schema; Java-only fields are not translated implicitly.
 * - Application preserves the generated entity's identifier, unique identity and passenger links.
 * - For spawn eggs, id selects the entity type. Other items require a matching created entity.
 * - Data is loaded on the server after the generated entity's native spawn initialization.
 * - Name visibility remains a separate Bedrock field: use CustomNameVisible to display CustomName.
 * - Dispensers and projectile ammunition retain the source stack's data through native setup.
 * - Items represented by blocks/BlockActor (such as item frames) have no Actor NBT target in Bedrock.
 *
 * ### Command examples:
 * @code
 * /give @s armor_stand[entity_data={id:"minecraft:armor_stand",CustomName:"Guard",CustomNameVisible:1b}]
 * @endcode
 */
class EntityDataComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "entity_data";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;
    MYCOMPANION_NDAPI static std::optional<EntityData> get(ItemStackBase const& stack);
};

} // namespace companion
