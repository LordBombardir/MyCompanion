#pragma once

#include "companion/component/ItemComponent.h"

#include <cstdint>

namespace companion {

/**
 * @brief Item tint component `minecraft:dyed_color`.
 *
 * @details Writes opaque ARGB to Bedrock's native `customColor` field. Native dyeable items
 * (leather armor, horse armor and compatible add-on items) use this color in their normal renderers.
 * This component does not turn a model without tint support into a dyeable model.
 *
 * ### Supported parameters:
 * - `<integer | list<number>>`: Packed RGB/ARGB or three finite RGB fractions in [0, 1].
 *   Alpha is forced to 255. The canonical component value contains only the RGB channels.
 *
 * ### Unsupported parameters:
 * - Java advanced-tooltip hexadecimal color display:
 *   - **Status**: [No plans to support] Bedrock retains its native dyed-item tooltip.
 *
 * ### Command examples:
 * @code
 * /give @s leather_helmet[dyed_color=0x7FFF33]
 * /give @s leather_chestplate[dyed_color=[0.5f,1.0f,0.2f]]
 * @endcode
 */
class DyedColorComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "dyed_color";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    MYCOMPANION_API void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override;
    MYCOMPANION_API void remove(ItemStackBase& stack) const override;

    MYCOMPANION_NDAPI static std::optional<std::uint32_t> get(ItemStackBase const& stack);
    MYCOMPANION_NDAPI std::optional<CompoundTagVariant> readValue(ItemStackBase const& stack) const override;
    MYCOMPANION_NDAPI bool matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const override;
};

} // namespace companion
