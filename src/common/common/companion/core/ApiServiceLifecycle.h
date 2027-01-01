#pragma once

#include <ll/api/Expected.h>

namespace ll::mod {
class NativeMod;
}

namespace companion::api {

[[nodiscard]] ll::Expected<void> registerApiService(ll::mod::NativeMod& mod);

void unregisterApiService();

} // namespace companion::api
