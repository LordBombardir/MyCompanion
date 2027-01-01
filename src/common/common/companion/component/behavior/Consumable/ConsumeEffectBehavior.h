#pragma once

#include "companion/component/structs/ConsumeEffect.h"

#include <span>

class Actor;

namespace companion {

class ConsumeEffectBehavior final {
public:
    static void apply(Actor& actor, std::span<ConsumeEffect const> effects);
};

} // namespace companion
