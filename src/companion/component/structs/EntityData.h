#pragma once

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTag.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

#include <string>
#include <string_view>

namespace companion {

struct EntityData {
    std::string mId;
    CompoundTag mData;

    [[nodiscard]] bool                            matches(std::string_view actorId) const;
    [[nodiscard]] CompoundTag                     toNbt() const;
    [[nodiscard]] static ll::Expected<EntityData> parse(CompoundTagVariant const& raw);
};

} // namespace companion
