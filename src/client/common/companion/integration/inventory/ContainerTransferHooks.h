#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerContainerTransferHooks();
void           unregisterContainerTransferHooks();

} // namespace companion
