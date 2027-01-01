#pragma once

#include "companion/component/ItemComponent.h"
#include "companion/component/structs/CustomModelData.h"

namespace companion {

/**
 * @brief Model selection and tint values component `minecraft:custom_model_data`.
 *
 * ### Supported parameters:
 * - floats: finite floating-point selection values; defaults to an empty list.
 * - flags: booleans; defaults to an empty list and is stored as a byte array.
 * - strings: selection strings; defaults to an empty list.
 * - colors: packed RGB integers or lists of three fractions in [0, 1].
 *   Fractions are truncated to 8-bit channels; colors are stored as an int array.
 *
 * ### Bedrock adaptation:
 * - Resource packs read the rendered item's values through
 *   query.mycompanion_model_float/flag/string/color(index[, fallback]).
 * - query.mycompanion_model_has_float/flag/string/color(index) distinguishes
 *   missing values, allowing a native render controller to select its fallback.
 * - Default fallbacks are 0, false, an empty string and white RGB respectively.
 *   Strings use native Molang string hashes; RGB integers fit exactly in a float.
 * - Queries use RenderParams' item stack, without guessing from a player's hand.
 *   Java item-model JSON files are not loaded by Bedrock.
 *
 * ### Command examples:
 * @code
 * /give @s bone[custom_model_data={floats:[4.0f],flags:[true],strings:["variant"],colors:[[0.5f,0.0f,1.0f]]}]
 * @endcode
 */
class CustomModelDataComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "custom_model_data";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant>      normalize(CompoundTagVariant const& raw) const override;
    MYCOMPANION_NDAPI static std::optional<CustomModelData> get(ItemStackBase const& stack);
};

} // namespace companion
