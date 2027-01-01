#include "companion/api/Utilities.h"

#include "companion/component/ComponentInputCodec.h"
#include "companion/component/util/ComponentSyntaxParser.h"
#include "companion/component/util/Identifier.h"
#include "companion/component/util/NbtUtils.h"
#include "companion/component/util/TextFormatter.h"

namespace companion::api {

static constexpr std::string_view SectionReset = "\xC2\xA7r";

std::string formatTextComponent(CompoundTagVariant const& text, bool italicDefault) {
    std::string formatted = TextFormatter::toLegacy(text);
    if (!italicDefault && !formatted.empty() && !formatted.starts_with(SectionReset)) {
        formatted.insert(0, SectionReset);
    }

    return formatted;
}

ll::Expected<std::string> formatTextComponentSnbt(std::string_view snbtOrJson, bool italicDefault) {
    auto const trimmed = nbt::trimWhitespace(snbtOrJson);
    if (trimmed.empty()) {
        return ll::makeStringError("Text component input must not be empty");
    }

    if (auto converted = nbt::tryParseJson(trimmed)) {
        if (auto valid = TextFormatter::validate(*converted, "text"); !valid) {
            return ll::forwardError(valid.error());
        }

        return formatTextComponent(*converted, italicDefault);
    }

    auto parsed = CompoundTagVariant::parse(trimmed);
    if (!parsed) {
        return ll::forwardError(parsed.error());
    }

    if (auto valid = TextFormatter::validate(*parsed, "text"); !valid) {
        return ll::forwardError(valid.error());
    }

    return formatTextComponent(*parsed, italicDefault);
}

bool isValidIdentifier(std::string_view id) { return Identifier::isValid(id); }

CompoundTagVariant jsonToNbt(Json::Value const& value) {
    auto converted = nbt::fromJson(value);
    if (!converted) {
        return CompoundTagVariant{};
    }

    return std::move(*converted);
}

Json::Value nbtToJson(CompoundTagVariant const& value) { return nbt::toJson(value); }

Json::Value encodeComponentsForGiveJson(CompoundTag const& components) {
    return ComponentInputCodec::encode(components);
}

ll::Expected<CompoundTag> decodeComponentsFromGiveJson(Json::Value const& root) {
    return ComponentInputCodec::decode(root);
}

ll::Expected<CompoundTag> parseCommandComponentSyntax(std::string_view bracketList) {
    return ComponentSyntaxParser::parseBracketList(bracketList);
}

} // namespace companion::api
