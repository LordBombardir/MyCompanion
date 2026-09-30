#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> applyHeadBlockRenderPatch();
void           restoreHeadBlockRenderPatch();

} // namespace companion
