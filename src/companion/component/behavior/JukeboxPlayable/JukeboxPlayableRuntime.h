#pragma once

#include <ll/api/Expected.h>

namespace companion {

[[nodiscard]] ll::Expected<> enableJukeboxPlayableRuntime();
void                         disableJukeboxPlayableRuntime();

[[nodiscard]] bool isJukeboxPlayableRuntimeEnabled();

} // namespace companion
