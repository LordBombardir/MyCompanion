#pragma once

#include <mc/deps/nbt/CompoundTagVariant.h>

namespace companion {

class ProfileSnapshot final {
public:
    static CompoundTagVariant prepare(CompoundTagVariant const& value);
};

} // namespace companion
