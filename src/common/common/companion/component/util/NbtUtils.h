#pragma once

#include "companion/api/Export.h"

#include <ll/api/Expected.h>
#include <mc/deps/json/Value.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace companion::nbt {

[[nodiscard]] MYCOMPANION_API std::string_view trimWhitespace(std::string_view text);

[[nodiscard]] std::optional<double> asNumber(CompoundTagVariant const& value);

[[nodiscard]] std::optional<std::int64_t> asInteger(CompoundTagVariant const& value);

[[nodiscard]] ll::Expected<int>
toInt(CompoundTagVariant const& value, std::string_view what, std::int64_t min, std::int64_t max);

[[nodiscard]] ll::Expected<float> toFloat(CompoundTagVariant const& value, std::string_view what);

[[nodiscard]] ll::Expected<bool> toBool(CompoundTagVariant const& value, std::string_view what);

[[nodiscard]] ll::Expected<std::string> toString(CompoundTagVariant const& value, std::string_view what);

[[nodiscard]] CompoundTagVariant const* find(CompoundTag const& tag, std::string_view key);

// Converts a JSON value (as passed to ItemStackBase::addComponents) into NBT.
// bool -> Byte, integer -> Int/Int64, real -> Double, string -> String, array -> List, object -> Compound.
[[nodiscard]] ll::Expected<CompoundTagVariant> fromJson(Json::Value const& value);

// Parses a JSON object/array string into NBT, returning std::nullopt if invalid.
[[nodiscard]] MYCOMPANION_API std::optional<CompoundTagVariant> tryParseJson(std::string_view text);

// Converts NBT into JSON.
[[nodiscard]] Json::Value toJson(CompoundTagVariant const& tag);
[[nodiscard]] Json::Value toJson(CompoundTag const& tag);

} // namespace companion::nbt
