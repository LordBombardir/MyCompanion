#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerMaxDamageHooks();
void           unregisterMaxDamageHooks();

} // namespace companion
