#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<>     registerGliderHook();
void               unregisterGliderHook();
[[nodiscard]] bool isGliderRuntimeEnabled();

} // namespace companion
