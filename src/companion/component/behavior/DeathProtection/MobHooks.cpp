#include "companion/component/behavior/DeathProtection/DeathProtectionBehavior.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/Mob.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    MobComponentDeathProtectionHook,
    ll::memory::HookPriority::Normal,
    Mob,
    &Mob::checkTotemDeathProtection,
    std::optional<float>,
    ActorDamageSource const& source
) {
    auto result = DeathProtectionBehavior::tryProtect(*this, source);
    return result.mHandled ? result.mHealthChange : origin(source);
}

} // namespace companion
