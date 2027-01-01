#pragma once

#include "companion/api/Export.h"
#include "companion/component/structs/SoundEvent.h"

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

namespace companion {

/**
 * @brief Parsed and validated instrument definition for `minecraft:instrument`.
 */
struct Instrument {
    std::optional<std::string> mId;
    std::optional<int>         mNativeVariant;
    SoundEvent                 mSound;
    float                      mUseDuration = 7.0f;
    float                      mRange       = 256.0f;
    CompoundTagVariant         mDescription{std::string{}};

    MYCOMPANION_NDAPI int                             durationTicks() const;
    MYCOMPANION_NDAPI CompoundTagVariant              toNbt() const;
    MYCOMPANION_NDAPI static ll::Expected<Instrument> parse(CompoundTagVariant const& raw);
};

} // namespace companion
