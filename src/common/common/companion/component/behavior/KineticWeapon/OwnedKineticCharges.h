#pragma once

class EntityContext;
class WeakEntityRef;
class Actor;

namespace companion {

// Tracks only initializations adapted by this module. No mod-owned component
// storage or vtable is left in the native entity registry after unloading.
class OwnedKineticCharges final {
public:
    static void forget(EntityContext& entity) noexcept;
    static void remember(WeakEntityRef const& owner) noexcept;

    [[nodiscard]] static bool owns(Actor const& actor) noexcept;
    [[nodiscard]] static bool clear() noexcept;
};

} // namespace companion
