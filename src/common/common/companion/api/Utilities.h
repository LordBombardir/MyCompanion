#pragma once

#include "companion/api/Export.h"

#include <ll/api/Expected.h>

#include <mc/deps/json/Value.h>
#include <mc/deps/nbt/CompoundTag.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

#include <string>
#include <string_view>

namespace companion::api {

MYCOMPANION_NDAPI std::string formatTextComponent(CompoundTagVariant const& text, bool italicDefault = true);

MYCOMPANION_NDAPI ll::Expected<std::string>
                  formatTextComponentSnbt(std::string_view snbtOrJson, bool italicDefault = true);

MYCOMPANION_NDAPI bool isValidIdentifier(std::string_view id);

MYCOMPANION_NDAPI CompoundTagVariant jsonToNbt(Json::Value const& value);

MYCOMPANION_NDAPI Json::Value nbtToJson(CompoundTagVariant const& value);

MYCOMPANION_NDAPI Json::Value encodeComponentsForGiveJson(CompoundTag const& components);

MYCOMPANION_NDAPI ll::Expected<CompoundTag> decodeComponentsFromGiveJson(Json::Value const& root);

MYCOMPANION_NDAPI ll::Expected<CompoundTag> parseCommandComponentSyntax(std::string_view bracketList);

} // namespace companion::api
