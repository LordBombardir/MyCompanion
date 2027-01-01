#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerBuildActionUseGuard();
void           unregisterBuildActionUseGuard();

} // namespace companion
