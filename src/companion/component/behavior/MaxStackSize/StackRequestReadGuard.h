#pragma once

namespace companion {

inline thread_local unsigned gStackRequestReadDepth = 0;

class StackRequestReadGuard final {
public:
    StackRequestReadGuard() { ++gStackRequestReadDepth; }
    ~StackRequestReadGuard() { --gStackRequestReadDepth; }

    StackRequestReadGuard(StackRequestReadGuard const&)            = delete;
    StackRequestReadGuard& operator=(StackRequestReadGuard const&) = delete;
};

} // namespace companion
