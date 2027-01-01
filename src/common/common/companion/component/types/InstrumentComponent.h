#pragma once

#include "companion/component/ItemComponent.h"
#include "companion/component/structs/Instrument.h"

namespace companion {

/**
 * @brief Instrument configuration component `minecraft:instrument`.
 *
 * @details Configures the sound, use duration and tooltip of a goat horn. On other items,
 * only the description is displayed; their existing use action is preserved.
 *
 * ### Supported parameters:
 * - A string: ponder_goat_horn, sing_goat_horn, seek_goat_horn, feel_goat_horn, admire_goat_horn,
 *   call_goat_horn, yearn_goat_horn or dream_goat_horn, optionally prefixed with minecraft:.
 * - A compound with required sound_event (sound ID or {sound_id, range}), use_duration
 *   (finite non-negative seconds), range (finite positive distance) and description (text component).
 *   Duration is floor(seconds * 20) and must fit Bedrock's signed 32-bit tick timer.
 *
 * ### Bedrock adaptation:
 * - Built-in IDs resolve to native horn variants 0-7 and Bedrock tooltip translation keys.
 * - Custom definitions use Bedrock resource sound IDs. Java horn sound IDs map to horn.call.0-7;
 *   Java instrument registries and durability_damage are unavailable and rejected.
 * - Sound is sent by the server within range; an explicit sound_event.range overrides it.
 *   Bedrock attenuation uses volume = range / 16. A sound range of zero is silent.
 * - use_duration changes the horn's use timer, not its native 140-tick cooldown.
 *   minecraft:use_cooldown configures cooldown separately.
 * - Descriptions use the client's current language and Bedrock text formatting. The instrument
 *   section respects minecraft:tooltip_display; a custom description replaces the horn variant line.
 *
 * ### Command examples:
 * @code
 * /give @s goat_horn[instrument="feel_goat_horn"]
 * /give @s goat_horn[instrument={sound_event:"random.fuse",use_duration:2,range:30,description:"prank!"}]
 * @endcode
 */
class InstrumentComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "instrument";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;
    MYCOMPANION_NDAPI static std::optional<Instrument> get(ItemStackBase const& stack);
};

} // namespace companion
