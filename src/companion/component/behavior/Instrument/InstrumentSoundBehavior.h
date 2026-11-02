#pragma once

#include "companion/component/structs/Instrument.h"

class Player;
class Vec3;

namespace companion {

class InstrumentSoundBehavior final {
public:
    [[nodiscard]] static std::optional<std::string> resourceName(Instrument const& instrument);
    static void play(Player& owner, Instrument const& instrument, Vec3 const& position);
};

} // namespace companion
