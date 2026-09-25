#pragma once

#include <mc/deps/nbt/CompoundTagVariant.h>

#include <string_view>

class ItemStackBase;

namespace companion {

// Low-level access to components stored in the mod's own tag:
// mUserData["mycompanion:components"][<id without namespace>].
class ComponentStorage final {
public:
    // Key of the mod's compound inside ItemStackBase::mUserData.
    static constexpr std::string_view kComponentsKey = "mycompanion:components";

    ComponentStorage() = delete;

    [[nodiscard]] static CompoundTag const* getAll(ItemStackBase const& stack);

    [[nodiscard]] static CompoundTagVariant const* get(ItemStackBase const& stack, std::string_view id);

    [[nodiscard]] static bool has(ItemStackBase const& stack, std::string_view id) { return get(stack, id) != nullptr; }

    static void set(ItemStackBase& stack, std::string_view id, CompoundTagVariant value);

    // Removes the component; drops the mod's tag (and mUserData) when they become empty,
    // so that the item stays stackable with plain vanilla items.
    static void remove(ItemStackBase& stack, std::string_view id);
};

} // namespace companion
