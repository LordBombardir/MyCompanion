#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerClientUseCooldownHooks();
void           unregisterClientUseCooldownHooks();

} // namespace companion
