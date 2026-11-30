#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerItemBindingHooks();
void           unregisterItemBindingHooks();

} // namespace companion
