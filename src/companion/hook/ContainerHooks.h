#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> applyTransferActionPatch();
void           restoreTransferActionPatch();

ll::Expected<> registerStackRequestRangeHook();
void           unregisterStackRequestRangeHook();

ll::Expected<> registerNetworkStackCountHook();
void           unregisterNetworkStackCountHook();

} // namespace companion
