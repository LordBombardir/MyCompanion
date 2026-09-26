#pragma once

#include <mc/deps/shared_types/legacy/LevelSoundEvent.h>

#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace companion {

using SoundEventIdentifier = std::variant<std::monostate, SharedTypes::Legacy::LevelSoundEvent, std::string>;

struct SoundEvent {
    SoundEventIdentifier soundId;
    std::optional<float> range;

    SoundEvent();
    explicit SoundEvent(SharedTypes::Legacy::LevelSoundEvent event, std::optional<float> rangeVal = std::nullopt);
    explicit SoundEvent(std::string soundName, std::optional<float> rangeVal = std::nullopt);

    SoundEvent(SoundEvent const& other);
    SoundEvent& operator=(SoundEvent const& other);

    SoundEvent(SoundEvent&& other) noexcept;
    SoundEvent& operator=(SoundEvent&& other) noexcept;

    ~SoundEvent() = default;

    [[nodiscard]] bool        empty() const;
    [[nodiscard]] std::string toString() const;

    [[nodiscard]] static SoundEvent fromString(std::string_view name, std::optional<float> rangeVal = std::nullopt);
};

} // namespace companion
