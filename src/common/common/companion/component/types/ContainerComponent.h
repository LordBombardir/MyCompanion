#pragma once

#include "companion/component/ItemComponent.h"

#include <ll/api/base/Containers.h>
#include <mc/world/item/ItemStack.h>

#include <cstdint>

namespace companion {

struct ContainerContents {
    ll::OrderedMap<std::uint8_t, ItemStack> mItems;
};

/**
 * @brief Container contents component `minecraft:container`.
 *
 * @details Converts nested item descriptions to native Bedrock `Items` NBT using ItemStack::save.
 * Existing container BlockActors load and persist this data during normal placement.
 * Shulker boxes use the native contents tooltip. No new BlockActor is created.
 *
 * ### Supported parameters:
 * - `<list<compound>>`: At most 256 entries, each with a unique `slot` in [0,255] and an `item`.
 * - `item.id` (string, required): An existing Bedrock item ID; minecraft: may be omitted.
 * - `item.count` (integer, default 1): Must fit the resulting item's actual stack limit.
 * - `item.components` (compound, optional): Nested components supported by this mod, including removals.
 * - `item.data` (integer, default 0): Bedrock auxiliary value in [0,32767].
 *
 * ### Bedrock adaptation:
 * - The receiving native container determines its usable slot count; entries outside its native
 *   capacity are not loaded by Bedrock. This component does not enlarge chests, furnaces or pots.
 * - Nested item descriptions are limited to 16 item levels.
 * - Items without an existing container BlockActor retain the data only while in item form.
 *
 * ### Command examples:
 * @code
 * /give @s barrel[container=[{slot:0,item:{id:apple,count:3}}]]
 * /give @s shulker_box[container=[{slot:1,item:{id:diamond_sword,components:{enchantments:{sharpness:3}}}}]]
 * @endcode
 */
class ContainerComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "container";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    MYCOMPANION_API void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override;
    MYCOMPANION_API void remove(ItemStackBase& stack) const override;

    MYCOMPANION_NDAPI std::optional<CompoundTagVariant> readValue(ItemStackBase const& stack) const override;
    MYCOMPANION_NDAPI bool matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const override;
    MYCOMPANION_NDAPI static std::optional<ContainerContents> get(ItemStackBase const& stack);
};

} // namespace companion
