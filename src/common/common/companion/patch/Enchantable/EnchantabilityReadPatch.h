#pragma once

#include <ll/api/Expected.h>

namespace companion {

[[nodiscard]] ll::Expected<> applyEnchantabilityReadPatch();
void                         restoreEnchantabilityReadPatch();

} // namespace companion
