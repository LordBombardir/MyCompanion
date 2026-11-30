#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerLodestoneFrameHooks();
void           unregisterLodestoneFrameHooks();

class LodestoneCompassFrames;

[[nodiscard]] ll::Expected<>          enableLodestoneCompassRuntime();
void                                  disableLodestoneCompassRuntime();
[[nodiscard]] bool                    isLodestoneCompassRuntimeEnabled();
[[nodiscard]] LodestoneCompassFrames& lodestoneCompassFrames();

} // namespace companion
