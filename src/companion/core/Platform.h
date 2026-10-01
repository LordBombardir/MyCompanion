#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> initPlatform();
ll::Expected<> disablePlatform();

} // namespace companion
