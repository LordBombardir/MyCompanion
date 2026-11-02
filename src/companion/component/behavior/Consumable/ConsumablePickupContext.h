#pragma once

#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/world/item/ItemDescriptor.h>

class Actor;
class ItemStackBase;

namespace companion {

// Per-operation food classification for native fox shareables. The definition,
// priorities, pickup limits and descriptors themselves remain native.
class ConsumablePickupContext final {
public:
    explicit ConsumablePickupContext(Actor const& owner);
    ~ConsumablePickupContext();

    ConsumablePickupContext(ConsumablePickupContext const&)            = delete;
    ConsumablePickupContext& operator=(ConsumablePickupContext const&) = delete;

    [[nodiscard]] static bool isCustomFood(ItemStackBase const& stack);
    static void               record(ItemDescriptor const& descriptor, bool customFood);
    [[nodiscard]] static bool matchesFood(ItemDescriptor const& rule, ItemDescriptor const& candidate);

private:
    [[nodiscard]] bool isActive() const;

    Actor const*                          mOwner;
    WeakEntityRef                         mOwnerRef;
    ItemDescriptor::BaseDescriptor const* mPendingDescriptor{};
    ConsumablePickupContext*              mPrevious;

    static thread_local ConsumablePickupContext* mCurrent;
};

} // namespace companion
