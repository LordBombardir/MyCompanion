#pragma once

#include <ll/api/mod/NativeMod.h>

namespace companion {

class MainManager final {
public:
    static ll::Expected<> initModWhileLoading(ll::mod::NativeMod& mod);
    static ll::Expected<> initModWhileEnabling(ll::mod::NativeMod& mod);

    static ll::Expected<> disableMod();
};

} // namespace companion
