#pragma once

#include <ll/api/Expected.h>

namespace companion {

[[nodiscard]] ll::Expected<> applyJukeboxReadPatch();
void                         restoreJukeboxReadPatch();

} // namespace companion
