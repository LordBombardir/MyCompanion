#pragma once

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

#include <cstdint>

namespace companion::color {

/// Accepts a packed 32-bit color or three finite RGB fractions; returns opaque RGB.
[[nodiscard]] ll::Expected<std::uint32_t> normalizeRgb(CompoundTagVariant const& value);

[[nodiscard]] std::int32_t opaqueArgb(std::uint32_t rgb);

} // namespace companion::color
