#pragma once

#include <ll/api/Expected.h>

namespace companion {

class HookManager final {
public:
    static ll::Expected<> initHooks();
    static ll::Expected<> disableHooks();
};

} // namespace companion
