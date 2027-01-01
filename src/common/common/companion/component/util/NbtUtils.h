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

MYCOMPANION_NDAPI std::string_view trimWhitespace(std::string_view text);

MYCOMPANION_NDAPI std::optional<double> asNumber(CompoundTagVariant const& value);

MYCOMPANION_NDAPI std::optional<std::int64_t> asInteger(CompoundTagVariant const& value);

MYCOMPANION_NDAPI ll::Expected<int>
toInt(CompoundTagVariant const& value, std::string_view what, std::int64_t min, std::int64_t max);

MYCOMPANION_NDAPI ll::Expected<float> toFloat(CompoundTagVariant const& value, std::string_view what);

MYCOMPANION_NDAPI ll::Expected<bool> toBool(CompoundTagVariant const& value, std::string_view what);

MYCOMPANION_NDAPI ll::Expected<std::string> toString(CompoundTagVariant const& value, std::string_view what);

MYCOMPANION_NDAPI CompoundTagVariant const* find(CompoundTag const& tag, std::string_view key);

// Converts a JSON value (as passed to ItemStackBase::addComponents) into NBT.
// bool -> Byte, integer -> Int/Int64, real -> Double, string -> String, array -> List, object -> Compound.
MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> fromJson(Json::Value const& value);

// Parses a JSON object/array string into NBT, returning std::nullopt if invalid.
MYCOMPANION_NDAPI std::optional<CompoundTagVariant> tryParseJson(std::string_view text);

// Converts NBT into JSON.
MYCOMPANION_NDAPI Json::Value toJson(CompoundTagVariant const& tag);
MYCOMPANION_NDAPI Json::Value toJson(CompoundTag const& tag);

} // namespace companion::nbt
