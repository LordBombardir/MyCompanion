#pragma once

#include <ll/api/Expected.h>

namespace companion {

[[nodiscard]] ll::Expected<> applyItemModelDroppedPatch();
void                         restoreItemModelDroppedPatch();

} // namespace companion
