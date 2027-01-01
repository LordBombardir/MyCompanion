#pragma once

#include "companion/component/ItemComponent.h"

namespace companion {

struct Food {
    int   mNutrition{};
    float mSaturation{};
    bool  mCanAlwaysEat{};

    MYCOMPANION_NDAPI CompoundTagVariant toNbt() const;
};

/**
 * @brief Food statistics component `minecraft:food`.
 *
 * @details Overrides the food statistics of this stack without modifying the shared Item.
 * Consumption and the item's native effects and remainders are handled separately.
 *
 * ### Supported parameters:
 * - `nutrition` (non-negative int, required): Restored hunger points.
 * - `saturation` (finite float, required): Restored saturation, in absolute points.
 * - `can_always_eat` (bool, optional): Allows eating at full hunger. Defaults to false.
 *
 * ### Bedrock adaptation:
 * - Native food uses a saturation multiplier. Player consumption instead applies the absolute
 *   amount through Bedrock's attribute system, including food with zero nutrition.
 * - Adding statistics alone does not make a non-consumable item edible.
 * - Native food effects, conversion items and hunger/saturation limits follow Bedrock rules.
 * - Feeding uses the entity's native healable-item list and filters. Accepted food restores nutrition
 *   health points (twice nutrition for wolves and nautiluses); food does not bypass taming/breeding rules.
 *
 * ### Command examples:
 * @code
 * /give @s melon_slice[food={nutrition:3,saturation:1,can_always_eat:true}]
 * @endcode
 */
class FoodComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "food";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;
    MYCOMPANION_NDAPI static std::optional<Food>       get(ItemStackBase const& stack);
};

} // namespace companion
