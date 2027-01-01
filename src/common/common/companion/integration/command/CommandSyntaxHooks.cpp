#include "companion/component/ComponentInputCodec.h"
#include "companion/component/util/ComponentSyntaxParser.h"
#include "companion/component/util/NbtUtils.h"

#include <ll/api/memory/Hook.h>
#include <mc/deps/json/FastWriter.h>
#include <mc/deps/json/Reader.h>
#include <mc/deps/json/Value.h>
#include <mc/deps/nbt/CompoundTag.h>
#include <mc/server/commands/CommandRegistry.h>
#include <nlohmann/json.hpp>

#include <cctype>
#include <charconv>
#include <optional>
#include <string>
#include <string_view>

namespace companion {

static bool isIdentifierChar(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == ':' || c == '.' || c == '/';
}

static bool readOptionalInteger(std::string_view& input, int& value) {
    if (input.empty()) return true;

    auto token = input.substr(0, input.find_first_of(" \t\n\r\f\v"));

    input = nbt::trimWhitespace(input.substr(token.size()));
    if (token.starts_with('+')) {
        token.remove_prefix(1);
        if (token.empty() || token.starts_with('-')) {
            return false;
        }
    }

    auto const* end    = token.data() + token.size();
    auto const  parsed = std::from_chars(token.data(), end, value);
    return parsed.ec == std::errc{} && parsed.ptr == end;
}

static std::optional<std::string> rewriteCommandIfComponentSyntax(std::string const& in) {
    std::string_view cmd     = in;
    std::string_view trimmed = nbt::trimWhitespace(cmd);

    if (trimmed.starts_with('/')) {
        trimmed.remove_prefix(1);
    }

    bool isGive        = false;
    bool isReplaceItem = false;
    if (trimmed.starts_with("give ") || trimmed.starts_with("give\t")) {
        isGive = true;
    } else if (trimmed.starts_with("replaceitem ") || trimmed.starts_with("replaceitem\t")) {
        isReplaceItem = true;
    }

    if (!isGive && !isReplaceItem) {
        return std::nullopt;
    }

    // Scan for '[' preceded by an item identifier (e.g. stick[ or minecraft:stick[)
    size_t searchPos       = 0;
    size_t openBracketPos  = std::string::npos;
    size_t closeBracketPos = std::string::npos;

    while (searchPos < in.size()) {
        size_t const idx = in.find('[', searchPos);
        if (idx == std::string::npos) {
            break;
        }

        if (idx > 0) {
            size_t idEnd   = idx;
            size_t idStart = idEnd;
            while (idStart > 0 && isIdentifierChar(in[idStart - 1])) {
                --idStart;
            }

            if (idStart < idEnd) {
                // Must not be a selector like @a, @e, @p, @s, @r
                bool const isSelector = idStart > 0 && in[idStart - 1] == '@';
                if (!isSelector) {
                    if (auto const closePos = ComponentSyntaxParser::findMatchingBracket(in, idx)) {
                        openBracketPos  = idx;
                        closeBracketPos = *closePos;
                        break;
                    }
                }
            }
        }

        searchPos = idx + 1;
    }

    if (openBracketPos == std::string::npos || closeBracketPos == std::string::npos) {
        return std::nullopt;
    }

    std::string_view const prefix = std::string_view(in).substr(0, openBracketPos);
    std::string_view const bracketSlice =
        std::string_view(in).substr(openBracketPos, closeBracketPos - openBracketPos + 1);
    std::string_view const suffix = nbt::trimWhitespace(std::string_view(in).substr(closeBracketPos + 1));

    auto parsedTag = ComponentSyntaxParser::parseBracketList(bracketSlice);
    if (!parsedTag) {
        return std::nullopt;
    }

    CompoundTag const& ourTag  = *parsedTag;
    Json::Value        ourJson = ComponentInputCodec::encode(ourTag);

    // Parse suffix into amount, data, existing json
    int amount = 1;
    int data   = 0;

    auto const bracePos = suffix.find('{');

    auto tokens = nbt::trimWhitespace(suffix.substr(0, bracePos));
    if (!readOptionalInteger(tokens, amount) || !readOptionalInteger(tokens, data) || !tokens.empty()) {
        return std::nullopt;
    }

    if (bracePos != std::string_view::npos) {
        auto const existingText = suffix.substr(bracePos);
        // Bedrock's Json::Reader may accept a valid root followed by extra tokens.
        if (!nlohmann::json::accept(existingText, /*ignore_comments=*/true)) return std::nullopt;

        Json::Value existing;
        if (!Json::Reader().parse(std::string(existingText), existing, false) || !existing.isObject()) {
            return std::nullopt;
        }

        for (auto const& name : existing.getMemberNames()) {
            if (!ourJson.isMember(name) && !ourTag.mTags.contains(name)) {
                ourJson[name] = existing[name];
            }
        }
    }

    std::string jsonStr = Json::FastWriter().write(ourJson);
    while (!jsonStr.empty() && (jsonStr.back() == '\r' || jsonStr.back() == '\n' || jsonStr.back() == ' ')) {
        jsonStr.pop_back();
    }

    return std::string(prefix) + " " + std::to_string(amount) + " " + std::to_string(data) + " " + jsonStr;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    CommandParserParseCommandHook,
    ll::memory::HookPriority::Normal,
    CommandRegistry::Parser,
    &CommandRegistry::Parser::parseCommand,
    bool,
    std::string const& in
) {
    if (auto const rewritten = rewriteCommandIfComponentSyntax(in)) {
        return origin(*rewritten);
    }

    return origin(in);
}

} // namespace companion
