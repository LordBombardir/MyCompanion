#pragma once

#include "companion/component/ItemComponent.h"

namespace companion {

/**
 * @brief Arbitrary data component `minecraft:custom_data`.
 *
 * @details Stores an isolated NBT compound on the stack. User keys are never merged into
 * native Bedrock item data, so custom data cannot overwrite durability, enchantments or components.
 *
 * ### Supported parameters:
 * - `<compound | SNBT string>`: Arbitrary nested NBT key-value pairs.
 *   String input must parse to a compound; the canonical value is always a compound.
 *
 * ### Command examples:
 * @code
 * /give @s iron_sword[custom_data={owner:"Alex",quest:{id:7}}]
 * @endcode
 */
class CustomDataComponent final : public ItemComponent {
public:
    static constexpr std::string_view kId = "custom_data";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] ll::Expected<CompoundTagVariant>  normalize(CompoundTagVariant const& raw) const override;
    [[nodiscard]] static std::optional<CompoundTag> get(ItemStackBase const& stack);
};

} // namespace companion
