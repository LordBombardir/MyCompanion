#pragma once

#include "companion/api/Export.h"

#include <optional>
#include <string>
#include <string_view>

namespace companion {

/**
 * @brief A built-in jukebox song mapped to its native Bedrock record item.
 */
struct JukeboxSong {
    std::string mId;
    std::string mRecordItemId;
    std::string mDescriptionKey;

    MYCOMPANION_NDAPI static std::optional<JukeboxSong> parseId(std::string_view id);
};

} // namespace companion
