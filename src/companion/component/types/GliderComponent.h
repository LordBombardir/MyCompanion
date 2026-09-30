#pragma once

#include "companion/component/ItemComponent.h"

namespace companion {

/**
 * @brief Glider flight component `minecraft:glider` (Java Edition 1.21.2+).
 *
 * @details Enables elytra-like gliding mechanics when the item is equipped in an armor slot
 * that matches the item's `equippable.slot` (by default torso/chest).
 * Fully integrated into the Bedrock flight mechanics:
 * - `Player::tryStartGliding`: allows gliding when jumping in mid-air.
 * - `Item::isFlyEnabled`: checks glider component on the equipped item.
 * - `Mob::updateGlidingDurability`: consumes 1 durability point every 20 flight ticks
 *   (unless the item has the `unbreakable` component).
 * - `Mob::$hurtArmorSlots`: protects glider items from taking damage on mob impact.
 * - ECS system hook (@ref GliderHooks): updates the internal entity can-glide flag.
 *
 * ### Supported parameters:
 * - `<unit>` (empty compound `{}`):
 *   Unit component; takes no additional parameters.
 *
 * ### Unsupported parameters:
 * - None. All features of this component are fully supported.
 *
 * ### Command examples:
 * @code
 * /give @s leather_chestplate[glider={}]
 * /give @s stick[glider={},equippable={slot:"chest"}]
 * @endcode
 */
class GliderComponent final : public UnitComponent {
public:
    static constexpr std::string_view kId = "glider";

    [[nodiscard]] std::string_view getId() const override { return kId; }

    [[nodiscard]] static bool has(ItemStackBase const& stack) { return isPresent(stack, kId); }
};

} // namespace companion
