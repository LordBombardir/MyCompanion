#pragma once

#include <ll/api/Expected.h>

namespace companion {

class RuntimeManager final {
public:
    static ll::Expected<> prepare();
    static ll::Expected<> init();
    static ll::Expected<> disable();
};

} // namespace companion
