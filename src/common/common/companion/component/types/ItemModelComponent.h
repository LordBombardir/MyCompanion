#pragma once

#include "companion/component/ItemComponent.h"

#include <string>

namespace companion {

/**
 * @brief Visual item model identifier component `minecraft:item_model`.
 *
 * ### Supported parameters:
 * - A resource identifier in namespace:path form; an omitted namespace is minecraft.
 * - The identifier selects a native Bedrock item definition for rendering only.
 * - Unknown definitions use the native update-block placeholder.
 *
 * ### Command examples:
 * @code
 * /give @s netherite_sword[item_model="minecraft:diamond_sword"]
 * @endcode
 */
class ItemModelComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "item_model";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant>  normalize(CompoundTagVariant const& raw) const override;
    MYCOMPANION_NDAPI static std::optional<std::string> get(ItemStackBase const& stack);

    // Native items also have a default model identity, even without a patch.
    MYCOMPANION_NDAPI static std::string effectiveId(ItemStackBase const& stack);
    MYCOMPANION_NDAPI bool matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const override;
};

} // namespace companion
