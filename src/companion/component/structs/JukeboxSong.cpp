#include "companion/component/structs/JukeboxSong.h"

#include "companion/component/util/Identifier.h"

#include <algorithm>
#include <array>

namespace companion {

namespace {

// Bedrock 26.51 has a native record and item.record_<name>.desc for each song.
constexpr std::array<std::string_view, 22> kSongs{
    "13",        "cat",   "blocks",       "chirp",   "far",       "mall", "mellohi", "stal",    "strad",
    "ward",      "11",    "wait",         "pigstep", "otherside", "5",    "relic",   "creator", "creator_music_box",
    "precipice", "tears", "lava_chicken", "bounce"
};

} // namespace

std::optional<JukeboxSong> JukeboxSong::parseId(std::string_view id) {
    if (!Identifier::isValid(id)) return std::nullopt;
    if (id.starts_with("minecraft:")) id.remove_prefix(10);
    if (std::find(kSongs.begin(), kSongs.end(), id) == kSongs.end()) return std::nullopt;

    return JukeboxSong{
        "minecraft:" + std::string(id),
        "minecraft:music_disc_" + std::string(id),
        "item.record_" + std::string(id) + ".desc"
    };
}

} // namespace companion
