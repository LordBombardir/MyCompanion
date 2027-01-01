#pragma once

#include <mc/deps/renderer/MatrixStack.h>

namespace companion {

// MatrixStackRef's SDK copy does not transfer ownership. Construct the member
// directly from push() so guaranteed copy elision keeps exactly one stack pop.
class MatrixStackScope final {
public:
    explicit MatrixStackScope(MatrixStack& stack) : mRef(stack.push(false)) {}

    MatrixStackScope(MatrixStackScope const&)            = delete;
    MatrixStackScope& operator=(MatrixStackScope const&) = delete;

    [[nodiscard]] Matrix* matrix() const { return mRef.mat; }

private:
    MatrixStack::MatrixStackRef mRef;
};

} // namespace companion
