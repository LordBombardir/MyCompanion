#pragma once

#include <ll/api/Expected.h>

namespace companion {

[[nodiscard]] ll::Expected<> enableInteractSwingNetwork();
void                         disableInteractSwingNetwork();

} // namespace companion
