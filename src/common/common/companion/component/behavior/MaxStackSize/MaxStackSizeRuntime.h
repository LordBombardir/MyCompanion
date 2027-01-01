#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> enableMaxStackSizeRuntime();
void           disableMaxStackSizeRuntime();
#ifdef LL_PLAT_C
ll::Expected<> registerMaxStackItemHooks();
void           unregisterMaxStackItemHooks();
#endif

} // namespace companion
