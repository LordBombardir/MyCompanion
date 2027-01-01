#pragma once

#include <ll/api/Expected.h>

namespace companion {

[[nodiscard]] ll::Expected<> applyConsumableUseAnimationPatch();
void                         restoreConsumableUseAnimationPatch();

} // namespace companion
