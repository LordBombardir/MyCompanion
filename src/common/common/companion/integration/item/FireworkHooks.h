#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerFireworkExplosionHook();
void           unregisterFireworkExplosionHook();

} // namespace companion
