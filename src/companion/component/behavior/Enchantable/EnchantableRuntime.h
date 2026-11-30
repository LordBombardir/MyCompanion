#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerEnchantableSelectionHook();
void           unregisterEnchantableSelectionHook();

[[nodiscard]] ll::Expected<> enableEnchantableRuntime();
void                         disableEnchantableRuntime();
[[nodiscard]] bool           isEnchantableRuntimeEnabled();

} // namespace companion
