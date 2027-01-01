#pragma once

#include "companion/component/ItemComponent.h"

#include <string>

namespace companion {

struct CookingNumber {
    float       mValue              = 0.0f;
    bool        mHalveInFastFurnace = false;
    bool        mDefaultSpeed       = false;
    std::string mProviderId;

    MYCOMPANION_NDAPI float resolve(bool fastFurnace) const;
};

struct CookingFuel {
    // Largest float below INT32_MAX; native furnace code converts a float duration to int.
    static constexpr int MaxBurnTicks = 2147483520;
    CookingNumber        mBurnTime;
    CookingNumber        mSpeedMultiplier;

    MYCOMPANION_NDAPI int   burnTicks(bool fastFurnace) const;
    MYCOMPANION_NDAPI float speed(bool fastFurnace) const;
    MYCOMPANION_NDAPI int   recipeTicks(bool fastFurnace) const;

    MYCOMPANION_NDAPI CompoundTagVariant toNbt() const;
};

/**
 * @brief Furnace fuel component `minecraft:cooking_fuel`.
 *
 * @details Enables this stack as furnace fuel and controls both burn duration and recipe speed.
 * The current fuel speed and ingredient's cooking duration survive saving the existing furnace.
 *
 * ### Supported parameters:
 * - `burn_time` (finite number or built-in provider ID, required): Ticks per consumed item,
 *   rounded to the nearest integer. Non-positive results do not consume fuel.
 * - `speed_multiplier` (finite number or built-in provider ID, required): Recipe speed;
 *   non-positive values act as 1. Cooking takes ceil(200 / speed) ticks, at least one.
 * - Built-in providers use minecraft:cooking/: time_coal, time_coal_block, time_lava_bucket,
 *   time_blaze_rod, time_boats, time_dried_kelp_block, time_bamboo, time_dry_plants,
 *   time_hanging_signs, time_roots, time_wood_blocks, time_wood_items_extra_small,
 *   time_wood_items_large, time_wood_items_small, time_wood_slabs, time_wool,
 *   time_wool_carpets, time_wool_slabs, normal_burn_time_reduction_factor,
 *   fast_burn_time_reduction_factor, normal_speed_multiplier, fast_speed_multiplier, speed_default.
 *
 * ### Bedrock adaptation:
 * - Bedrock furnace recipes have a fixed base cooking duration of 200 ticks. A constant speed
 *   applies equally in furnaces, smokers and blast furnaces. speed_default selects 1 or 2.
 * - time_* providers halve burn time in smokers/blast furnaces; constant burn_time does not.
 * - Other Java provider IDs are rejected. Native recipe selection, output, XP and fuel remainders remain.
 * - Burn duration is limited to 2147483520 ticks and cooking duration to INT32_MAX ticks.
 *   Too-small positive speeds are rejected. Full-width timers are saved in additional native BlockActor NBT.
 *
 * ### Command examples:
 * @code
 * /give @s diorite[cooking_fuel={burn_time:400,speed_multiplier:2}]
 * /give @s
 * cobblestone[cooking_fuel={burn_time:"minecraft:cooking/time_coal",speed_multiplier:"minecraft:cooking/speed_default"}]
 * @endcode
 */
class CookingFuelComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "cooking_fuel";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant>  normalize(CompoundTagVariant const& raw) const override;
    MYCOMPANION_NDAPI static std::optional<CookingFuel> get(ItemStackBase const& stack);
};

} // namespace companion
