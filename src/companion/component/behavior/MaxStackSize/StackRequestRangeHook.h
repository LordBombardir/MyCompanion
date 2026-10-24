#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerStackRequestRangeHook();
void           unregisterStackRequestRangeHook();

} // namespace companion
