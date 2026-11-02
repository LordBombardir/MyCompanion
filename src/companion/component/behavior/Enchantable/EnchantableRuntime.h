#pragma once

#include <ll/api/Expected.h>

namespace companion {

[[nodiscard]] ll::Expected<> enableEnchantableRuntime();
void                         disableEnchantableRuntime();
[[nodiscard]] bool           isEnchantableRuntimeEnabled();

} // namespace companion
