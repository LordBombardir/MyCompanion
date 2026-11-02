#pragma once

#include <ll/api/Expected.h>

namespace companion {

[[nodiscard]] ll::Expected<> registerDisplayedItemHooks();
void                         unregisterDisplayedItemHooks();

} // namespace companion
