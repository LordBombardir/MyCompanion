#pragma once

#include "companion/component/ItemComponent.h"

#include <ll/api/base/Containers.h>
#include <mc/world/item/enchanting/Enchant.h>

namespace companion {

struct Enchantments {
    ll::OrderedMap<Enchant::Type, int> mLevels;

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> toNbt() const;
};

/**
 * @brief Native enchantment component `minecraft:enchantments`.
 *
 * @details Replaces the stack's native `ench` list. Bedrock handles combat, durability,
 * harvesting, enchantment glint and tooltips from this list. Reading this component consults
 * the native list so enchanting-table and anvil changes are reflected immediately.
 *
 * ### Supported parameters:
 * - `<enchantment ID>: <level>`: Bedrock enchantment name, optionally prefixed with minecraft:,
 *   and a level in [0, 255]. Level zero omits that enchantment.
 *   Java binding_curse/vanishing_curse and Bedrock binding/vanishing are accepted.
 *
 * ### Bedrock adaptation:
 * - Only enchantments present in Bedrock 26.51 are accepted, including lunge.
 * - Bedrock uses the same native list for enchanted books. Books retain Bedrock's native
 *   stored-enchantment behavior; this does not introduce Java's separate active book enchantments.
 * - An empty component omits the native ench tag, so it does not block enchanting-table use.
 *
 * ### Unsupported parameters:
 * - Java-only enchantments such as sweeping_edge and custom Java enchantment definitions:
 *   - **Status**: [No plans to support] There is no corresponding Bedrock enchantment implementation.
 *
 * ### Command examples:
 * @code
 * /give @s wooden_sword[enchantments={sharpness:3,knockback:2}]
 * @endcode
 */
class EnchantmentsComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "enchantments";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    MYCOMPANION_API void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override;
    MYCOMPANION_API void remove(ItemStackBase& stack) const override;

    MYCOMPANION_NDAPI static std::optional<Enchantments> get(ItemStackBase const& stack);
    MYCOMPANION_NDAPI std::optional<CompoundTagVariant> readValue(ItemStackBase const& stack) const override;
    MYCOMPANION_NDAPI bool matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const override;
};

} // namespace companion
