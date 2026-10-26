#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerProfileDisplayRenderHook();
void           unregisterProfileDisplayRenderHook();

} // namespace companion
