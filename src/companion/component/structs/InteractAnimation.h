#pragma once

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

namespace companion {

enum class InteractAnimationType { Whack, Stab, None };

struct InteractAnimation {
    InteractAnimationType mType     = InteractAnimationType::Whack;
    int                   mDuration = 6;

    [[nodiscard]] CompoundTag                            toNbt() const;
    [[nodiscard]] static ll::Expected<InteractAnimation> parse(CompoundTagVariant const& raw);
};

} // namespace companion
