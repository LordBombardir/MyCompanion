#pragma once

#include <ll/api/Expected.h>

namespace companion {

[[nodiscard]] ll::Expected<> enableDyeRuntime();
void                         disableDyeRuntime();
[[nodiscard]] bool           isDyeRuntimeEnabled();

} // namespace companion
