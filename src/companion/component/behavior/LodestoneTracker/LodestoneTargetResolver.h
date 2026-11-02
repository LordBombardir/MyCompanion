#pragma once

#include "companion/component/structs/LodestoneTracker.h"

#include <mc/world/level/dimension/DimensionType.h>

#include <optional>
#include <string_view>

class Level;
class DimensionManager;

namespace companion {

enum class LodestoneTargetState { Unavailable, Present, Missing };

class LodestoneTargetResolver final {
public:
    [[nodiscard]] static std::optional<DimensionType> resolveDimension(Level const& level, std::string_view identifier);
    [[nodiscard]] static std::optional<DimensionType>
    resolveDimension(DimensionManager const& manager, std::string_view identifier);
    [[nodiscard]] static std::optional<std::string> dimensionIdentifier(Level const& level, DimensionType dimension);

    // Only observes already available server chunks. It never creates dimensions,
    // requests chunks or changes the world's position-tracking database.
    [[nodiscard]] static LodestoneTargetState query(Level& level, LodestoneTracker::Target const& target);
};

} // namespace companion
