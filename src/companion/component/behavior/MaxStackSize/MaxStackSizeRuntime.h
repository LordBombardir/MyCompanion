#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> enableMaxStackSizeRuntime();
void           disableMaxStackSizeRuntime();

} // namespace companion
