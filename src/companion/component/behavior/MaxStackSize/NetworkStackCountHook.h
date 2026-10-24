#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerNetworkStackCountHook();
void           unregisterNetworkStackCountHook();

} // namespace companion
