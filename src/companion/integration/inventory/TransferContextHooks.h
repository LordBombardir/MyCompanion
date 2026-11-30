#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerTransferContextHooks();
void           unregisterTransferContextHooks();

} // namespace companion
