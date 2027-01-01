#pragma once

#include <mc/world/item/ItemStack.h>

#include <optional>

class ItemStackBase;
class RecordItemComponent;

namespace companion {

class JukeboxPlayableBehavior final {
public:
    [[nodiscard]] static std::optional<bool>        canInsert(ItemStackBase const& stack);
    [[nodiscard]] static std::optional<ItemStack>   playbackStack(ItemStackBase const& stack);
    [[nodiscard]] static RecordItemComponent const* recordForTooltip(ItemStackBase const& stack);
};

// The direct interaction reads this predicate before resolving music-disc playback.
[[nodiscard]] bool readJukeboxMusicDisk(ItemStackBase const* stack);

} // namespace companion
