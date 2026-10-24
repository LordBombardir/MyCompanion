#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> applyTransferActionPatch();
void           restoreTransferActionPatch();

} // namespace companion
