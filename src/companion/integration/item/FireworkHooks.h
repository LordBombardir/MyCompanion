#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerFireworksHooks();
void           unregisterFireworksHooks();
ll::Expected<> registerFireworkExplosionHook();
void           unregisterFireworkExplosionHook();

} // namespace companion
