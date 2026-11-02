#pragma once

#include <optional>

class ItemStackBase;
class RecordItemComponent;

namespace companion {

class JukeboxPlayableBehavior final {
public:
    [[nodiscard]] static std::optional<bool> canInsert(ItemStackBase const& stack);
};

// Called only at jukebox read sites. The native stack and its shared Item stay unchanged.
[[nodiscard]] bool                       readJukeboxMusicDisk(ItemStackBase const* stack);
[[nodiscard]] bool                       readJukeboxComponentBased(ItemStackBase const* stack);
[[nodiscard]] RecordItemComponent const* readJukeboxRecord(ItemStackBase const* stack);

} // namespace companion
