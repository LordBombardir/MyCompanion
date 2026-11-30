#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerClientConnectionHooks();
void           unregisterClientConnectionHooks();

} // namespace companion
