#include "companion/component/types/MaxStackSizeComponent.h"
#include "companion/component/util/NbtUtils.h"

#include <ll/api/memory/Hook.h>

#include <mc/deps/json/FastWriter.h>
#include <mc/deps/json/Reader.h>
#include <mc/deps/json/Value.h>
#include <mc/deps/nbt/ByteTag.h>
#include <mc/deps/nbt/CompoundTag.h>
#include <mc/deps/nbt/CompoundTagVariant.h>
#include <mc/server/commands/CommandItem.h>
#include <mc/server/commands/CommandRegistry.h>
#include <mc/world/item/ItemInstance.h>
#include <mc/world/item/ItemStack.h>

#include <algorithm>

#include <cctype>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace companion {

namespace {

std::string_view trim(std::string_view sv) {
    while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.front()))) {
        sv.remove_prefix(1);
    }
    while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.back()))) {
        sv.remove_suffix(1);
    }

    return sv;
}

bool isIdentifierChar(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == ':' || c == '.' || c == '/';
}

std::optional<std::string> rewriteCommandIfComponentSyntax(std::string const& in) {
    std::string_view cmd     = in;
    std::string_view trimmed = trim(cmd);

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
                bool isSelector = false;
                if (idStart > 0 && in[idStart - 1] == '@') {
                    isSelector = true;
                }

                if (!isSelector) {
                    // Found item identifier before '[', now find matching ']'
                    int  depth   = 0;
                    char inQuote = 0;

                    size_t j = idx;
                    for (; j < in.size(); ++j) {
                        char c = in[j];
                        if (inQuote) {
                            if (c == '\\' && j + 1 < in.size()) {
                                ++j;
                            } else if (c == inQuote) {
                                inQuote = 0;
                            }
                        } else {
                            if (c == '"' || c == '\'') {
                                inQuote = c;
                            } else if (c == '[') {
                                ++depth;
                            } else if (c == ']') {
                                --depth;
                                if (depth == 0) {
                                    openBracketPos  = idx;
                                    closeBracketPos = j;
                                    break;
                                }
                            }
                        }
                    }

                    if (openBracketPos != std::string::npos) {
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

    std::string_view prefix = std::string_view(in).substr(0, openBracketPos);
    std::string_view compContent =
        std::string_view(in).substr(openBracketPos + 1, closeBracketPos - openBracketPos - 1);
    std::string_view suffix = trim(std::string_view(in).substr(closeBracketPos + 1));

    // Parse compContent into comma-separated entries at top level
    std::vector<std::string_view> entries;

    int    depthBrace   = 0;
    int    depthBracket = 0;
    char   inQuote      = 0;
    size_t entryStart   = 0;

    for (size_t i = 0; i < compContent.size(); ++i) {
        char c = compContent[i];
        if (inQuote) {
            if (c == '\\' && i + 1 < compContent.size()) {
                ++i;
            } else if (c == inQuote) {
                inQuote = 0;
            }
        } else {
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
            } else if (c == ',' && depthBrace == 0 && depthBracket == 0) {
                entries.push_back(compContent.substr(entryStart, i - entryStart));
                entryStart = i + 1;
            }
        }
    }
    if (entryStart < compContent.size()) {
        entries.push_back(compContent.substr(entryStart));
    }

    CompoundTag ourTag;
    for (auto const rawEntry : entries) {
        auto entry = trim(rawEntry);
        if (entry.empty()) {
            continue;
        }

        if (entry.starts_with('!')) {
            ourTag[std::string(entry)] = CompoundTagVariant(ByteTag(1));
            continue;
        }

        // Find '=' at top level
        size_t eqPos    = std::string_view::npos;
        int    dBrace   = 0;
        int    dBracket = 0;
        char   q        = 0;
        for (size_t i = 0; i < entry.size(); ++i) {
            char c = entry[i];
            if (q) {
                if (c == '\\' && i + 1 < entry.size()) {
                    ++i;
                } else if (c == q) {
                    q = 0;
                }
            } else {
                if (c == '"' || c == '\'') {
                    q = c;
                } else if (c == '{') {
                    ++dBrace;
                } else if (c == '}') {
                    --dBrace;
                } else if (c == '[') {
                    ++dBracket;
                } else if (c == ']') {
                    --dBracket;
                } else if (c == '=' && dBrace == 0 && dBracket == 0) {
                    eqPos = i;
                    break;
                }
            }
        }

        if (eqPos == std::string_view::npos) {
            return std::nullopt;
        }

        std::string_view key    = trim(entry.substr(0, eqPos));
        std::string_view valStr = trim(entry.substr(eqPos + 1));

        std::string_view unquoted = valStr;
        if (unquoted.size() >= 2
            && ((unquoted.front() == '\'' && unquoted.back() == '\'')
                || (unquoted.front() == '"' && unquoted.back() == '"'))) {
            unquoted = trim(unquoted.substr(1, unquoted.size() - 2));
        }

        if ((unquoted.starts_with('{') && unquoted.ends_with('}'))
            || (unquoted.starts_with('[') && unquoted.ends_with(']'))) {
            Json::Reader reader;
            Json::Value  jsonVal;
            if (reader.parse(std::string(unquoted), jsonVal, false)) {
                if (auto converted = nbt::fromJson(jsonVal)) {
                    ourTag[std::string(key)] = std::move(*converted);
                    continue;
                }
            }
        }

        auto parsed = CompoundTagVariant::parse(valStr);
        if (parsed) {
            if (parsed->is_array()) {
                CompoundTagVariant unpackedList = CompoundTagVariant::array();
                for (auto const& item : parsed->get<ListTag>()) {
                    if (item.getId() == Tag::String) {
                        std::string_view elemStr = trim(item.get<StringTag>());
                        if ((elemStr.starts_with('{') && elemStr.ends_with('}'))
                            || (elemStr.starts_with('[') && elemStr.ends_with(']'))) {
                            Json::Reader reader;
                            Json::Value  jsonVal;
                            if (reader.parse(std::string(elemStr), jsonVal, false)) {
                                if (auto converted = nbt::fromJson(jsonVal)) {
                                    unpackedList.push_back(std::move(*converted));
                                    continue;
                                }
                            }
                        }
                    }
                    unpackedList.push_back(CompoundTagVariant{item});
                }
                *parsed = std::move(unpackedList);
            }
            ourTag[std::string(key)] = std::move(*parsed);
        } else if (valStr == "true") {
            ourTag[std::string(key)] = CompoundTagVariant(ByteTag(1));
        } else if (valStr == "false") {
            ourTag[std::string(key)] = CompoundTagVariant(ByteTag(0));
        } else {
            return std::nullopt;
        }
    }

    Json::Value ourJson = nbt::toJson(ourTag);

    // Parse suffix into amount, data, existing json
    int amount = 1;
    int data   = 0;

    if (!suffix.empty()) {
        size_t           bracePos  = suffix.find('{');
        std::string_view tokenPart = (bracePos != std::string_view::npos) ? trim(suffix.substr(0, bracePos)) : suffix;

        if (!tokenPart.empty()) {
            size_t           spacePos = tokenPart.find_first_of(" \t");
            std::string_view amountStr =
                (spacePos != std::string_view::npos) ? tokenPart.substr(0, spacePos) : tokenPart;
            try {
                amount = std::stoi(std::string(amountStr));
            } catch (...) {}

            if (spacePos != std::string_view::npos) {
                std::string_view dataStr = trim(tokenPart.substr(spacePos + 1));
                if (!dataStr.empty()) {
                    try {
                        data = std::stoi(std::string(dataStr));
                    } catch (...) {}
                }
            }
        }

        if (bracePos != std::string_view::npos) {
            std::string  existingJsonStr(suffix.substr(bracePos));
            Json::Value  existingJson;
            Json::Reader reader;
            if (reader.parse(existingJsonStr, existingJson, false) && existingJson.isObject()) {
                for (auto const& name : existingJson.getMemberNames()) {
                    if (!ourJson.isMember(name)) {
                        ourJson[name] = existingJson[name];
                    }
                }
            }
        }
    }

    std::string jsonStr = Json::FastWriter().write(ourJson);
    while (!jsonStr.empty() && (jsonStr.back() == '\r' || jsonStr.back() == '\n' || jsonStr.back() == ' ')) {
        jsonStr.pop_back();
    }

    return std::string(prefix) + " " + std::to_string(amount) + " " + std::to_string(data) + " " + jsonStr;
}

} // namespace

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

LL_AUTO_TYPE_INSTANCE_HOOK(
    CommandItemCreateInstanceHook,
    ll::memory::HookPriority::Normal,
    CommandItem,
    static_cast<std::optional<ItemInstance> (CommandItem::*)(int, int, CommandOutput&, bool) const>(
        &CommandItem::createInstance
    ),
    std::optional<ItemInstance>,
    int            count,
    int            aux,
    CommandOutput& output,
    bool           requireExactAux
) {
    auto res = origin(count > 0 ? 1 : count, aux, output, requireExactAux);
    if (res.has_value() && count > 1) {
        res->mCount = static_cast<uchar>(std::clamp(count, 1, 99));
    }

    return res;
}

#ifdef LL_PLAT_C
LL_AUTO_TYPE_INSTANCE_HOOK(
    CommandItemCreateInstanceSingleArgHook,
    ll::memory::HookPriority::Normal,
    CommandItem,
    static_cast<ItemInstance (CommandItem::*)(int) const>(&CommandItem::createInstance),
    ItemInstance,
    int count
) {
    auto res = origin(count > 0 ? 1 : count);
    if (!res.isNull() && count > 1) {
        res.mCount = static_cast<uchar>(std::clamp(count, 1, 99));
    }

    return res;
}
#endif

} // namespace companion
