#pragma once

#include "companion/api/Export.h"

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

#include <cstdint>
#include <string>
#include <vector>

namespace companion {

/**
 * @brief Validated model selection and tint values for `minecraft:custom_model_data`.
 */
struct CustomModelData {
    std::vector<float>         mFloats;
    std::vector<bool>          mFlags;
    std::vector<std::string>   mStrings;
    std::vector<std::uint32_t> mColors;

    MYCOMPANION_NDAPI CompoundTag                          toNbt() const;
    MYCOMPANION_NDAPI static ll::Expected<CustomModelData> parse(CompoundTagVariant const& raw);
};

} // namespace companion
