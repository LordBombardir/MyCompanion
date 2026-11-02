#pragma once

#include "companion/component/behavior/KineticWeapon/KineticUseMotion.h"

class Actor;
class ItemStackBase;

namespace companion {

class KineticAnimationState final {
public:
    [[nodiscard]] static std::optional<KineticUseMotion>
    motion(Actor const& actor, ItemStackBase const* rendered, float frameAlpha);
};

} // namespace companion
