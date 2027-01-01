#pragma once

#include <mc/deps/nbt/CompoundTagVariant.h>

#include <optional>

class BlockActor;

namespace companion {

class LockBlockData final {
public:
    static void set(BlockActor const& actor, std::optional<CompoundTagVariant> value);

    [[nodiscard]] static std::optional<CompoundTagVariant> get(BlockActor const* actor);

    static void load(BlockActor const& actor, CompoundTag const& tag);
    static void save(BlockActor const& actor, CompoundTag& tag);

    [[nodiscard]] static bool saveItemData(BlockActor const& actor, CompoundTag& tag);
};

} // namespace companion
