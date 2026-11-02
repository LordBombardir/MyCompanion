#pragma once

#include "companion/component/structs/SoundEvent.h"

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

namespace companion {

class SoundEventNbt final {
public:
    [[nodiscard]] static ll::Expected<SoundEvent> parse(CompoundTagVariant const& raw);
    [[nodiscard]] static CompoundTagVariant       write(SoundEvent const& sound);
};

} // namespace companion
