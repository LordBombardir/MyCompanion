#pragma once

#include "companion/api/Export.h"

#include <mc/deps/shared_types/legacy/LevelSoundEvent.h>

#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace companion {

using SoundEventIdentifier = std::variant<std::monostate, SharedTypes::Legacy::LevelSoundEvent, std::string>;

/**
 * @brief Parsed sound event with an optional range override.
 */
struct SoundEvent {
    SoundEventIdentifier mSoundId;
    std::optional<float> mRange;

    MYCOMPANION_API SoundEvent();
    MYCOMPANION_API explicit SoundEvent(
        SharedTypes::Legacy::LevelSoundEvent event,
        std::optional<float>                 range = std::nullopt
    );
    MYCOMPANION_API explicit SoundEvent(std::string soundName, std::optional<float> range = std::nullopt);

    MYCOMPANION_API             SoundEvent(SoundEvent const& other);
    MYCOMPANION_API SoundEvent& operator=(SoundEvent const& other);

    MYCOMPANION_API             SoundEvent(SoundEvent&& other) noexcept;
    MYCOMPANION_API SoundEvent& operator=(SoundEvent&& other) noexcept;

    ~SoundEvent() = default;

    MYCOMPANION_NDAPI bool empty() const;
    MYCOMPANION_NDAPI std::string toString() const;

    MYCOMPANION_NDAPI static SoundEvent fromString(std::string_view name, std::optional<float> range = std::nullopt);
};

} // namespace companion
