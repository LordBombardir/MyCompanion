#pragma once

#include <ll/api/Expected.h>

namespace companion {

[[nodiscard]] ll::Expected<> applyFirstPersonSwingPatch();
void                         restoreFirstPersonSwingPatch();

} // namespace companion
