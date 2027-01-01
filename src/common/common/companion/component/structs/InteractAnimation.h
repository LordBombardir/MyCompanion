#pragma once

#include "companion/api/Export.h"

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

namespace companion {

enum class InteractAnimationType { Whack, Stab, None };

struct InteractAnimation {
    InteractAnimationType mType     = InteractAnimationType::Whack;
    int                   mDuration = 6;

    MYCOMPANION_NDAPI CompoundTag                            toNbt() const;
    MYCOMPANION_NDAPI static ll::Expected<InteractAnimation> parse(CompoundTagVariant const& raw);
};

} // namespace companion
