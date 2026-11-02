#pragma once

#include "companion/component/structs/Profile.h"

#include <mc/deps/nbt/CompoundTagVariant.h>
#include <optional>

class BlockActor;
class CompoundTag;

namespace companion {

class ProfileBlockData final {
public:
    static constexpr std::string_view kTag = "mycompanion:profile";

    static void set(BlockActor const& actor, std::optional<CompoundTagVariant> value);

    static std::optional<CompoundTagVariant> get(BlockActor const* actor);

    static std::optional<Profile> getProfile(BlockActor const* actor);

    static void load(BlockActor const& actor, CompoundTag const& tag, bool fullLoad);
    static void save(BlockActor const& actor, CompoundTag& tag);
    static bool saveItemData(BlockActor const& actor, CompoundTag& tag);
    static void clear();
};
} // namespace companion
