#pragma once

#include <ll/api/Expected.h>

class EntityContext;

namespace companion {

struct KineticWeapon;

[[nodiscard]] ll::Expected<> enableKineticWeaponRuntime();
void                         disableKineticWeaponRuntime();

[[nodiscard]] bool isKineticWeaponRuntimeEnabled();
[[nodiscard]] bool startKineticWeaponFallback(EntityContext& entity, KineticWeapon const& config);

} // namespace companion
