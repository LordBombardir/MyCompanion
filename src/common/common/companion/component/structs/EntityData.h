#pragma once

#include "companion/api/Export.h"

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTag.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

#include <string>
#include <string_view>

namespace companion {

struct EntityData {
    std::string mId;
    CompoundTag mData;

    MYCOMPANION_NDAPI bool                            matches(std::string_view actorId) const;
    MYCOMPANION_NDAPI CompoundTag                     toNbt() const;
    MYCOMPANION_NDAPI static ll::Expected<EntityData> parse(CompoundTagVariant const& raw);
};

} // namespace companion
