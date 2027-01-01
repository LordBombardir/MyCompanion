#pragma once

#include "companion/component/ItemComponent.h"
#include "companion/component/structs/JukeboxSong.h"

namespace companion {

/**
 * @brief Jukebox song component `minecraft:jukebox_playable`.
 *
 * @details Allows the item to play the selected song in a jukebox, independently of its type.
 * The native jukebox stores and ejects the original item with its components.
 *
 * ### Supported parameters:
 * - A string: 13, cat, blocks, chirp, far, mall, mellohi, stal, strad, ward, 11, wait,
 *   pigstep, otherside, 5, relic, creator, creator_music_box, precipice, tears, lava_chicken
 *   or bounce, optionally prefixed with minecraft:.
 *
 * ### Bedrock adaptation:
 * - Song IDs map to native Bedrock record items. Their RecordItemComponent supplies the
 *   sound, duration and comparator signal; no Java timing or redstone values are copied.
 * - Custom Java song registries and inline definitions are unavailable and rejected.
 * - Manual insertion and hoppers retain native consumption, inventory rules, redstone,
 *   sound lifecycle and block-actor persistence. Shared item definitions are not changed.
 * - The native song description uses the client's current language and respects
 *   minecraft:tooltip_display. A song override replaces the original disc's description.
 *
 * ### Command examples:
 * @code
 * /give @s diamond[jukebox_playable="pigstep"]
 * @endcode
 */
class JukeboxPlayableComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "jukebox_playable";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant>  normalize(CompoundTagVariant const& raw) const override;
    MYCOMPANION_NDAPI static std::optional<JukeboxSong> get(ItemStackBase const& stack);
};

} // namespace companion
