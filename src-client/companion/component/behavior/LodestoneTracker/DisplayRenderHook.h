#pragma once

#include <ll/api/Expected.h>

namespace companion {

[[nodiscard]] ll::Expected<> registerLodestoneDisplayHook();
void                         unregisterLodestoneDisplayHook();

} // namespace companion
