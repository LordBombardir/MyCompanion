#pragma once

#include <ll/api/Expected.h>

namespace companion {

[[nodiscard]] ll::Expected<> applyDyeReadPatch();
void                         restoreDyeReadPatch();

} // namespace companion
