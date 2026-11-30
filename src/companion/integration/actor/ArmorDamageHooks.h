#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerArmorDamageHook();
void           unregisterArmorDamageHook();

} // namespace companion
