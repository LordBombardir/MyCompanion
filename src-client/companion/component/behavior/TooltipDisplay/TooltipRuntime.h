#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> enableTooltipRuntime();
void           disableTooltipRuntime();

} // namespace companion
