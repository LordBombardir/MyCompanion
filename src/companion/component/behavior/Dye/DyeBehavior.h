#pragma once

#include <mc/world/item/ItemColor.h>

class ItemStackBase;

namespace companion {

// Stack-aware adapters for native consumers. Ordinary stacks keep Item's virtual
// behavior; component values become visible only while the runtime is enabled.
[[nodiscard]] bool      isStackDye(ItemStackBase const* stack);
[[nodiscard]] ItemColor readStackDyeColor(ItemStackBase const* stack);

} // namespace companion
