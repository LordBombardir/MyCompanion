#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerStackRequestReadHook();
void           unregisterStackRequestReadHook();

inline thread_local unsigned gStackRequestReadDepth = 0;

class StackRequestReadGuard final {
public:
    StackRequestReadGuard() { ++gStackRequestReadDepth; }
    ~StackRequestReadGuard() { --gStackRequestReadDepth; }

    StackRequestReadGuard(StackRequestReadGuard const&)            = delete;
    StackRequestReadGuard& operator=(StackRequestReadGuard const&) = delete;
};

} // namespace companion
