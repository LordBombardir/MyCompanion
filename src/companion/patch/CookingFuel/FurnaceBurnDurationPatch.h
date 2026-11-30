#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> applyFurnaceBurnDurationPatch();
void           restoreFurnaceBurnDurationPatch();

} // namespace companion
