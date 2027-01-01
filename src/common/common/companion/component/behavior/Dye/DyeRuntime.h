#pragma once

#include <ll/api/Expected.h>

namespace companion {

#ifdef LL_PLAT_C
ll::Expected<> registerSignDyeHooks();
void           unregisterSignDyeHooks();
#endif

[[nodiscard]] ll::Expected<> enableDyeRuntime();
void                         disableDyeRuntime();
[[nodiscard]] bool           isDyeRuntimeEnabled();

} // namespace companion
