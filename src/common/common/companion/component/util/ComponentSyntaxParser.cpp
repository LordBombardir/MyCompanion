#include "companion/component/util/ComponentSyntaxParser.h"

#include "companion/component/util/NbtUtils.h"

#include <mc/deps/nbt/ByteTag.h>
#include <mc/deps/nbt/CompoundTagVariant.h>
#include <mc/deps/nbt/ListTag.h>
#include <mc/deps/nbt/StringTag.h>

#include <fmt/format.h>

#include <vector>

namespace companion {

static ll::Expected<std::string_view> unwrapBracketList(std::string_view input) {
    auto const trimmed = nbt::trimWhitespace(input);
    if (trimmed.empty()) {
        return std::string_view{};
    }

    if (!trimmed.starts_with('[')) {
        return trimmed;
    }

    auto const closePos = ComponentSyntaxParser::findMatchingBracket(trimmed, 0);
    if (!closePos) {
        return ll::makeStringError("Unmatched '[' in component syntax");
    }

    if (*closePos + 1 != trimmed.size()) {
        return ll::makeStringError("Unexpected trailing characters after closing ']'");
    }

    return trimmed.substr(1, *closePos - 1);
}

static ll::Expected<std::vector<std::string_view>> splitTopLevelEntries(std::string_view content) {
    std::vector<std::string_view> entries;

    int         depthBrace   = 0;
    int         depthBracket = 0;
    char        inQuote      = 0;
    std::size_t entryStart   = 0;

    for (std::size_t i = 0; i < content.size(); ++i) {
        char const c = content[i];
        if (inQuote != 0) {
            if (c == '\\' && i + 1 < content.size()) {
                ++i;
            } else if (c == inQuote) {
                inQuote = 0;
            }

            continue;
        }

        if (c == '"' || c == '\'') {
            inQuote = c;
        } else if (c == '{') {
            ++depthBrace;
        } else if (c == '}') {
            --depthBrace;
            if (depthBrace < 0) {
                return ll::makeStringError("Unmatched '}' in component syntax");
            }
        } else if (c == '[') {
            ++depthBracket;
        } else if (c == ']') {
            --depthBracket;
            if (depthBracket < 0) {
                return ll::makeStringError("Unmatched ']' in component syntax");
            }
        } else if (c == ',' && depthBrace == 0 && depthBracket == 0) {
            entries.push_back(content.substr(entryStart, i - entryStart));
            entryStart = i + 1;
        }
    }

    if (inQuote != 0) {
        return ll::makeStringError("Unterminated string literal in component syntax");
    }

    if (depthBrace != 0) {
        return ll::makeStringError("Unmatched '{' in component syntax");
    }

    if (depthBracket != 0) {
        return ll::makeStringError("Unmatched '[' in component syntax");
    }

    if (entryStart < content.size()) {
        entries.push_back(content.substr(entryStart));
    }

    return entries;
}

static std::size_t findTopLevelEquals(std::string_view entry) {
    int  depthBrace   = 0;
    int  depthBracket = 0;
    char inQuote      = 0;

    for (std::size_t i = 0; i < entry.size(); ++i) {
        char const c = entry[i];
        if (inQuote != 0) {
            if (c == '\\' && i + 1 < entry.size()) {
                ++i;
            } else if (c == inQuote) {
                inQuote = 0;
            }

            continue;
        }

        if (c == '"' || c == '\'') {
            inQuote = c;
        } else if (c == '{') {
            ++depthBrace;
        } else if (c == '}') {
            --depthBrace;
        } else if (c == '[') {
            ++depthBracket;
        } else if (c == ']') {
            --depthBracket;
        } else if (c == '=' && depthBrace == 0 && depthBracket == 0) {
            return i;
        }
    }

    return std::string_view::npos;
}

static std::string_view unquoteOuter(std::string_view value) {
    if (value.size() >= 2
        && ((value.front() == '\'' && value.back() == '\'') || (value.front() == '"' && value.back() == '"'))) {
        return nbt::trimWhitespace(value.substr(1, value.size() - 2));
    }

    return value;
}

static CompoundTagVariant unpackJsonListElements(ListTag const& list) {
    CompoundTagVariant unpacked = CompoundTagVariant::array();
    for (auto const& item : list) {
        if (item.getId() == Tag::String) {
            if (auto converted = nbt::tryParseJson(item.get<StringTag>())) {
                unpacked.push_back(std::move(*converted));
                continue;
            }
        }

        unpacked.push_back(CompoundTagVariant{item});
    }

    return unpacked;
}

std::optional<std::size_t> ComponentSyntaxParser::findMatchingBracket(std::string_view text, std::size_t openPos) {
    if (openPos >= text.size() || text[openPos] != '[') {
        return std::nullopt;
    }

    int  depthBrace   = 0;
    int  depthBracket = 0;
    char inQuote      = 0;

    for (std::size_t i = openPos; i < text.size(); ++i) {
        char const c = text[i];
        if (inQuote != 0) {
            if (c == '\\' && i + 1 < text.size()) {
                ++i;
            } else if (c == inQuote) {
                inQuote = 0;
            }

            continue;
        }

        if (c == '"' || c == '\'') {
            inQuote = c;
        } else if (c == '{') {
            ++depthBrace;
        } else if (c == '}') {
            --depthBrace;
            if (depthBrace < 0) {
                return std::nullopt;
            }
        } else if (c == '[') {
            ++depthBracket;
        } else if (c == ']') {
            --depthBracket;
            if (depthBracket == 0) {
                if (depthBrace != 0) {
                    return std::nullopt;
                }

                return i;
            }
        }
    }

    return std::nullopt;
}

ll::Expected<CompoundTag> ComponentSyntaxParser::parseBracketList(std::string_view input) {
    auto content = unwrapBracketList(input);
    if (!content) {
        return ll::forwardError(content.error());
    }

    CompoundTag result;
    if (nbt::trimWhitespace(*content).empty()) {
        return result;
    }

    auto entries = splitTopLevelEntries(*content);
    if (!entries) {
        return ll::forwardError(entries.error());
    }

    for (auto const rawEntry : *entries) {
        auto const entry = nbt::trimWhitespace(rawEntry);
        if (entry.empty()) {
            continue;
        }

        if (entry.starts_with('!')) {
            auto const removeId = nbt::trimWhitespace(entry.substr(1));
            if (removeId.empty()) {
                return ll::makeStringError("Empty component id after '!'");
            }

            result["!" + std::string{removeId}] = CompoundTagVariant{ByteTag{1}};
            continue;
        }

        auto const eqPos = findTopLevelEquals(entry);
        if (eqPos == std::string_view::npos) {
            return ll::makeStringError(fmt::format("Expected '=' in component entry: {}", entry));
        }

        auto const key    = nbt::trimWhitespace(entry.substr(0, eqPos));
        auto const valStr = nbt::trimWhitespace(entry.substr(eqPos + 1));
        if (key.empty()) {
            return ll::makeStringError(fmt::format("Empty component key in entry: {}", entry));
        }

        if (valStr.empty()) {
            return ll::makeStringError(fmt::format("Empty value for component: {}", key));
        }

        if (auto converted = nbt::tryParseJson(unquoteOuter(valStr))) {
            result[std::string{key}] = std::move(*converted);
            continue;
        }

        auto parsed = CompoundTagVariant::parse(valStr);
        if (parsed) {
            if (parsed->is_array()) {
                *parsed = unpackJsonListElements(parsed->get<ListTag>());
            }

            result[std::string{key}] = std::move(*parsed);
            continue;
        }

        if (valStr == "true") {
            result[std::string{key}] = CompoundTagVariant{ByteTag{1}};
        } else if (valStr == "false") {
            result[std::string{key}] = CompoundTagVariant{ByteTag{0}};
        } else {
            return ll::makeStringError(
                fmt::format("Invalid value for component '{}': {}", key, parsed.error().message())
            );
        }
    }

    return result;
}

} // namespace companion
