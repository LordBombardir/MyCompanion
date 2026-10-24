#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerGliderHook();
void           unregisterGliderHook();

} // namespace companion
