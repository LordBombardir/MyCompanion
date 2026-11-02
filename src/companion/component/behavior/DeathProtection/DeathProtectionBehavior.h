#pragma once

#include <optional>

class ActorDamageSource;
class Mob;

namespace companion {

struct DeathProtectionResult {
    bool                 mHandled = false;
    std::optional<float> mHealthChange;
};

class DeathProtectionBehavior final {
public:
    [[nodiscard]] static DeathProtectionResult tryProtect(Mob& mob, ActorDamageSource const& source);
};

} // namespace companion
