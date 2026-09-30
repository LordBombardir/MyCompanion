#pragma once

#include "companion/component/ItemComponent.h"

#include <string>

namespace companion {

/**
 * @brief Parsed configuration of the `minecraft:use_cooldown` component.
 */
struct UseCooldown {
    float                      seconds;
    std::optional<std::string> cooldownGroup; // std::nullopt => the item's own id is the group
};

/**
 * @brief Item use cooldown component `minecraft:use_cooldown` (Java Edition 1.21.2+).
 *
 * @details Applies a usage cooldown to this item and any other items sharing the same cooldown
 * group when successfully used. Prevents rapid continuous consumption or activation
 * (e.g., ender pearls, chorus fruit, custom abilities).
 *
 * ### Supported parameters:
 * - `seconds` (float, required):
 *   Cooldown duration in seconds (must be a positive non-zero value).
 * - `cooldown_group` (string, optional):
 *   Resource location identifier of the cooldown group. If omitted, defaults to the item's own type identifier.
 *
 * ### Unsupported parameters:
 * - None. All features of this component are fully supported.
 *
 * ### Command examples:
 * @code
 * /give @s ender_pearl[use_cooldown={seconds:1.0f}]
 * /give @s chorus_fruit[use_cooldown={seconds:5.0f,cooldown_group:"minecraft:chorus_fruit"}]
 * @endcode
 */
class UseCooldownComponent final : public ItemComponent {
public:
    static constexpr std::string_view kId = "use_cooldown";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    [[nodiscard]] static std::optional<UseCooldown> get(ItemStackBase const& stack);
};

} // namespace companion
