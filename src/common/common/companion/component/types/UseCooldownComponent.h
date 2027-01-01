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
 *   All items carrying this group share one timer per player. The item being used supplies its duration;
 *   other items in the group are blocked for that duration, even if their own seconds value differs.
 *   An omitted namespace means `minecraft:`. Separate groups have independent timers.
 *
 * ### Unsupported parameters:
 * - None. All features of this component are fully supported.
 *
 * ### Command examples:
 * @code
 * /give @s ender_pearl[use_cooldown={seconds:1.0f}]
 * /give @s chorus_fruit[use_cooldown={seconds:5.0f,cooldown_group:"minecraft:chorus_fruit"}]
 * /give @s ender_pearl[use_cooldown={seconds:16.0f,cooldown_group:"companion:throwables"}] 2
 * /give @s snowball[use_cooldown={seconds:5.0f,cooldown_group:"companion:throwables"}] 2
 * @endcode
 */
class UseCooldownComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "use_cooldown";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    MYCOMPANION_NDAPI static std::optional<UseCooldown> get(ItemStackBase const& stack);
};

} // namespace companion
