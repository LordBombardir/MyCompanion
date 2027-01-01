#pragma once

#include "companion/component/structs/SoundEvent.h"

class Actor;
class Vec3;

namespace companion {

class ConsumableSoundBehavior final {
public:
    // Server-authoritative sound, limited to observers in the actor's dimension.
    static void play(Actor& actor, SoundEvent const& sound, Vec3 const& position);
};

} // namespace companion
