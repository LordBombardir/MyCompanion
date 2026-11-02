#pragma once

#include "companion/component/structs/SoundEvent.h"

#include <optional>
#include <string>

class Actor;
class Vec3;

namespace companion {

class KineticSoundBehavior final {
public:
    [[nodiscard]] static std::optional<SoundEvent>  hitSound(Actor& owner) noexcept;
    [[nodiscard]] static std::optional<std::string> resourceName(SoundEvent const& sound);

    static void play(Actor& owner, SoundEvent const& sound, Vec3 const& position) noexcept;
};

} // namespace companion
