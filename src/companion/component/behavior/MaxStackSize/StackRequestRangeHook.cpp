#include "companion/component/behavior/MaxStackSize/StackRequestRangeHook.h"
#include "companion/component/behavior/MaxStackSize/StackRequestReadGuard.h"
#include "companion/interop/cereal/IntNumericConstraint.h"

#include <ll/api/memory/Hook.h>
#include <ll/api/memory/Signature.h>

#include <cmath>
#include <cstdint>

namespace cereal {
class SerializerContext;
}

namespace companion {
namespace {

void* sRangeValidationTarget = nullptr;
bool  sRangeValidationHooked = false;

} // namespace

// Numeric validator for ConstraintHandle<BasicNumericConstraint<int>>.
// Signature covers the prologue and the signed minimum load.
LL_STATIC_HOOK(
    StackRequestRangeValidationHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sRangeValidationTarget),
    void,
    IntNumericConstraintHandle const* constraint,
    double                            value,
    cereal::SerializerContext&        context
) {
    if (gStackRequestReadDepth != 0 && value >= 65.0 && value <= 99.0 && std::trunc(value) == value) {
        // Only extend stack-action amount constraints. Shared schemas stay immutable.
        if (constraint->mConstraint.mMinimum == 1 && constraint->mConstraint.mMaximum == 64) {
            return;
        }
    }

    origin(constraint, value, context);
}

ll::Expected<> registerStackRequestRangeHook() {
    if (sRangeValidationHooked) {
        return {};
    }

    using namespace ll::memory_literals;
    sRangeValidationTarget =
        "55 41 57 41 56 56 57 53 48 81 EC F8 00 00 00 48 8D AC 24 80 00 00 00 66 0F 29 7D 60 66 0F 29 75 50 48 C7 45 48 FE FF FF FF 4C 89 C6 48 89 CA F2 0F 2A 51 20"_sig
            .resolve();
    if (!sRangeValidationTarget) {
        return ll::makeStringError("Cereal stack request range validator signature not found");
    }

    int const status = StackRequestRangeValidationHook::hook();
    if (status != 0) {
        return ll::makeStringError(fmt::format("Failed to hook cereal stack request range validator: {}", status));
    }

    sRangeValidationHooked = true;
    return {};
}

void unregisterStackRequestRangeHook() {
    if (sRangeValidationHooked) {
        StackRequestRangeValidationHook::unhook();
        sRangeValidationHooked = false;
    }
}

} // namespace companion
