#pragma once

#include "companion/component/ItemComponent.h"
#include "companion/component/structs/LodestoneTracker.h"

namespace companion {

/**
 * @brief Lodestone target component `minecraft:lodestone_tracker`.
 *
 * @details Stores a compass target and whether its lodestone should be checked.
 * Provides typed access for compass rendering and server-side target checks.
 *
 * ### Supported parameters:
 * - `target` (compound, optional): Target position and dimension. Omission describes a spinning compass.
 *   - `pos` (int array or integer list, required): Exactly three signed 32-bit coordinates.
 *   - `dimension` (string, required): Dimension identifier; a missing namespace becomes minecraft:.
 * - `tracked` (bool, optional): Remove the component when the loaded target has no lodestone; defaults to true.
 *
 * ### Bedrock adaptation:
 * - The description is stored in component NBT, independently of the native world's trackingHandle database.
 * - Reading, applying or removing this description does not allocate or destroy native tracking records.
 * - The command transport preserves pos as an NBT int array.
 * - Rendering applies to compass and lodestone_compass, including GUI slots, held items,
 *   dropped items, item frames and shelves. Other items retain the data without compass rendering.
 * - A missing target or a target in another dimension makes the needle spin.
 * - Server checks run once per second in player inventories, offhand and equipment slots.
 *   Unloaded chunks and unavailable dimensions are left alone; checking does not load chunks.
 * - Using the compass on a lodestone delegates to Bedrock, then updates this target with tracked=true.
 * - The native localized Lodestone Compass name is used unless item_name overrides it.
 *
 * ### Command examples:
 * @code
 * /give @s compass[lodestone_tracker={target:{pos:[I;1,64,3],dimension:"overworld"},tracked:false}]
 * /give @s compass[lodestone_tracker={}]
 * /give @s compass[!lodestone_tracker]
 * @endcode
 */
class LodestoneTrackerComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "lodestone_tracker";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant>       normalize(CompoundTagVariant const& raw) const override;
    MYCOMPANION_NDAPI static std::optional<LodestoneTracker> get(ItemStackBase const& stack);
};

} // namespace companion
