#pragma once

#include <mc/deps/nbt/CompoundTagVariant.h>

#include <string_view>

class ItemStackBase;

namespace companion {

// Native items can carry block data at the root or inside BlockEntityTag.
// Keep existing wrapped fields consistent so placement cannot restore stale values.
class ContainerItemData final {
public:
    static void set(ItemStackBase& stack, std::string_view key, CompoundTagVariant value);
    static void erase(ItemStackBase& stack, std::string_view key);

    [[nodiscard]] static CompoundTagVariant const* get(ItemStackBase const& stack, std::string_view key);
};

} // namespace companion
