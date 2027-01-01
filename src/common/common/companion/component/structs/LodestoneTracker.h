#pragma once

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTag.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

#include <array>
#include <optional>
#include <string>

namespace companion {

struct LodestoneTracker {
    struct Target {
        std::array<int, 3> mPos{};
        std::string        mDimension;

        bool operator==(Target const&) const = default;
    };

    std::optional<Target> mTarget;
    bool                  mTracked = true;

    [[nodiscard]] CompoundTag                           toNbt() const;
    [[nodiscard]] static ll::Expected<LodestoneTracker> parse(CompoundTagVariant const& raw);
};

} // namespace companion
