#pragma once

#include "companion/component/ItemComponent.h"
#include "companion/component/structs/ItemPredicate.h"

namespace companion {

/**
 * @brief Container key predicate component `minecraft:lock`.
 *
 * ### Supported parameters:
 * - `items` (string or list<string>, optional): Bedrock item IDs or one #Bedrock item tag.
 * - `count` (integer or compound, optional): Exact count or inclusive non-negative min/max.
 * - `components` (compound, optional): Exact values of components supported by this mod.
 * - `predicates.custom_data` (compound, optional): Partial matching of custom NBT data.
 *
 * ### Bedrock adaptation:
 * - Item tags refer to Bedrock item tags; Java tag definitions are not imported.
 * - Other Java sub-predicates are rejected explicitly.
 * - Item selectors contain at most 1024 IDs; nested predicates are limited to 16 levels.
 * - Partial NBT matching is limited to 64 levels and 65536 value comparisons.
 * - Container data uses an existing BlockActor; no BlockActor is created for ordinary blocks.
 * - Opening checks the main hand; a double chest requires both halves' predicates to pass.
 * - Spectators bypass the check. Breaking blocks and automated transfers are unaffected.
 *
 * ### Command examples:
 * @code
 * /give @s chest[lock={components:{"minecraft:item_model":"minecraft:diamond"}}]
 * /give @s furnace[lock={components:{"minecraft:custom_name":"Furnace Key"}}]
 * /give @s barrel[lock={items:["minecraft:oak_planks","minecraft:diamond"],count:6,predicates:{custom_data:{bar:foo}}}]
 * @endcode
 */
class LockComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "lock";

    static constexpr std::string_view BlockTag = "mycompanion:lock";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    MYCOMPANION_API void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override;
    MYCOMPANION_API void remove(ItemStackBase& stack) const override;

    MYCOMPANION_NDAPI std::optional<CompoundTagVariant> readValue(ItemStackBase const& stack) const override;
    MYCOMPANION_NDAPI bool matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const override;
    MYCOMPANION_NDAPI static std::optional<ItemPredicate> get(ItemStackBase const& stack);
};

} // namespace companion
