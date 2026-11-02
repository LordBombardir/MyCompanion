#include "companion/component/util/TextFormatter.h"

#include "companion/component/util/NbtUtils.h"

#include <mc/deps/json/Reader.h>
#include <mc/deps/json/Value.h>

#include <fmt/format.h>

#include <array>
#include <charconv>
#include <cstdint>
#include <limits>
#include <optional>

namespace companion {

namespace {

constexpr std::string_view kSection = "\xC2\xA7"; // "§"

std::string_view trimWhitespace(std::string_view sv) {
    while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.front()))) {
        sv.remove_prefix(1);
    }
    while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.back()))) {
        sv.remove_suffix(1);
    }
    return sv;
}

std::string cleanQuotes(std::string_view s) {
    if (s.size() >= 2 && ((s.front() == '\'' && s.back() == '\'') || (s.front() == '"' && s.back() == '"'))) {
        s.remove_prefix(1);
        s.remove_suffix(1);
    }

    return std::string{s};
}

struct LegacyColor {
    std::string_view name; // Java text component color name; empty for Bedrock-only colors
    char             code;
    std::uint32_t    rgb; // Bedrock foreground color (differs from Java for 7, 8, 9, a-f)
};

// clang-format off

// Bedrock Edition palette.
// Note: "§g" (minecoin_gold) is intentionally excluded: it is unavailable on PlayStation.
constexpr std::array<LegacyColor, 28> kColors{{
    {"black",        '0', 0x000000},
    {"dark_blue",    '1', 0x0000AA},
    {"dark_green",   '2', 0x00AA00},
    {"dark_aqua",    '3', 0x00AAAA},
    {"dark_red",     '4', 0xAA0000},
    {"dark_purple",  '5', 0xAA00AA},
    {"gold",         '6', 0xFFAA00},
    {"gray",         '7', 0xC5C5C5},
    {"dark_gray",    '8', 0x545454},
    {"blue",         '9', 0x447FFF},
    {"green",        'a', 0x54FF54},
    {"aqua",         'b', 0x54FFFF},
    {"red",          'c', 0xFF5454},
    {"light_purple", 'd', 0xFF54FF},
    {"yellow",       'e', 0xFFFF54},
    {"white",        'f', 0xFFFFFF},
    {{},             'h', 0xD9CCB8}, // material_quartz
    {{},             'i', 0xA9B4B7}, // material_iron
    {{},             'j', 0x8F727D}, // material_netherite
    {{},             'm', 0xEE222C}, // material_redstone
    {{},             'n', 0xC87363}, // material_copper
    {{},             'p', 0xFFBF1E}, // material_gold
    {{},             'q', 0x13A045}, // material_emerald
    {{},             's', 0x5FECFF}, // material_diamond
    {{},             't', 0x577BFF}, // material_lapis
    {{},             'u', 0xB66CDD}, // material_amethyst
    {{},             'v', 0xFF6A00}, // material_resin
    {{},             'w', 0x8BB3FF}, // party_blue
}};
// clang-format on

std::optional<char> colorCode(std::string_view color) {
    for (auto const& entry : kColors) {
        if (!entry.name.empty() && entry.name == color) {
            return entry.code;
        }
    }

    if (color.size() == 7 && color.front() == '#') {
        std::uint32_t rgb{};

        auto const result = std::from_chars(color.data() + 1, color.data() + color.size(), rgb, 16);
        if (result.ec != std::errc{} || result.ptr != color.data() + color.size()) {
            return std::nullopt;
        }

        auto const channel = [](std::uint32_t value, int shift) { return static_cast<int>((value >> shift) & 0xFF); };

        char best = 'f';

        int bestDistance = std::numeric_limits<int>::max();
        for (auto const& entry : kColors) {
            int const dr = channel(rgb, 16) - channel(entry.rgb, 16);
            int const dg = channel(rgb, 8) - channel(entry.rgb, 8);
            int const db = channel(rgb, 0) - channel(entry.rgb, 0);

            int const distance = dr * dr + dg * dg + db * db;
            if (distance < bestDistance) {
                bestDistance = distance;
                best         = entry.code;
            }
        }

        return best;
    }

    return std::nullopt;
}

struct Style {
    std::optional<char> color;
    std::optional<bool> bold;
    std::optional<bool> italic;
    std::optional<bool> obfuscated;

    [[nodiscard]] Style inherit(Style const& parent) const {
        return {
            color ? color : parent.color,
            bold ? bold : parent.bold,
            italic ? italic : parent.italic,
            obfuscated ? obfuscated : parent.obfuscated,
        };
    }

    [[nodiscard]] std::string codes() const {
        std::string out;
        auto const  add = [&out](char code) {
            out += kSection;
            out += code;
        };

        if (italic.has_value() && !*italic) add('r');
        if (color) add(*color);
        if (obfuscated.value_or(false)) add('k');
        if (bold.value_or(false)) add('l');
        if (italic.value_or(false)) add('o');

        return out;
    }
};

std::optional<bool> optionalBool(CompoundTag const& tag, std::string_view key) {
    if (auto const* value = nbt::find(tag, key)) {
        if (auto result = nbt::toBool(*value, key)) {
            return *result;
        }
    }

    return std::nullopt;
}

Style readStyle(CompoundTag const& tag) {
    Style style;

    auto findField = [&](std::string_view k1, std::string_view k2) -> CompoundTagVariant const* {
        if (auto const* v = nbt::find(tag, k1)) return v;
        return nbt::find(tag, k2);
    };

    if (auto const* color = findField("color", "'color'"); color && color->is_string()) {
        style.color = colorCode(cleanQuotes(std::string_view{color->get<StringTag>()}));
    }

    // clang-format off
    style.bold = optionalBool(tag, "bold").has_value() ? optionalBool(tag, "bold") : optionalBool(tag, "'bold'");
    style.italic = optionalBool(tag, "italic").has_value() ? optionalBool(tag, "italic") : optionalBool(tag, "'italic'");
    style.obfuscated = optionalBool(tag, "obfuscated").has_value() ? optionalBool(tag, "obfuscated") : optionalBool(tag, "'obfuscated'");
    // clang-format on

    return style;
}

std::string plainText(CompoundTag const& tag) {
    for (auto key : {"text", "fallback", "translate", "keybind", "'text'"}) {
        if (auto const* value = nbt::find(tag, key); value && value->is_string()) {
            return cleanQuotes(std::string_view{value->get<StringTag>()});
        }
    }

    return {};
}

class Flattener {
public:
    explicit Flattener(TextFormatter::TranslationResolver const* translate = nullptr) : mTranslate(translate) {}

    std::string result;

    void visit(CompoundTagVariant const& component, Style const& parent) {
        if (component.is_string()) {
            std::string_view const raw     = component.get<StringTag>();
            std::string_view const trimmed = trimWhitespace(raw);
            if ((trimmed.starts_with('{') && trimmed.ends_with('}'))
                || (trimmed.starts_with('[') && trimmed.ends_with(']'))) {
                Json::Value  jsonVal;
                Json::Reader reader;
                if (reader.parse(std::string(trimmed), jsonVal, false)) {
                    if (auto converted = nbt::fromJson(jsonVal)) {
                        visit(*converted, parent);
                        return;
                    }
                }
            }

            emit(cleanQuotes(raw), parent);
        } else if (component.is_array()) {
            auto const& list = component.get<ListTag>();
            if (list.empty()) return;

            CompoundTagVariant const first{list.front()};

            Style const firstStyle = styleOf(first).inherit(parent);
            visit(first, parent);
            for (size_t i = 1; i < list.size(); ++i) {
                visit(CompoundTagVariant{list[i]}, firstStyle);
            }
        } else if (component.is_object()) {
            auto const& tag = component.get<CompoundTag>();

            Style const style = readStyle(tag).inherit(parent);
            emit(text(tag, style), style);

            if (auto const* extra = nbt::find(tag, "extra"); extra && extra->is_array()) {
                for (auto const& child : extra->get<ListTag>()) {
                    visit(CompoundTagVariant{child}, style);
                }
            }
        }
    }

private:
    std::string                               mCurrentCodes;
    TextFormatter::TranslationResolver const* mTranslate;

    std::string text(CompoundTag const& tag, Style const& style) const {
        auto const* key = nbt::find(tag, "translate");
        if (!mTranslate || !key || !key->is_string() || nbt::find(tag, "text")) return plainText(tag);

        std::vector<std::string> params;
        if (auto const* with = nbt::find(tag, "with"); with && with->is_array()) {
            for (auto const& value : with->get<ListTag>()) {
                Flattener argument(mTranslate);
                argument.visit(CompoundTagVariant{value}, style);

                auto const inherited = style.codes();
                if (argument.result.starts_with(inherited)) argument.result.erase(0, inherited.size());
                if (argument.result.find(kSection) != std::string::npos)
                    argument.result += std::string{kSection} + 'r' + inherited;

                params.push_back(std::move(argument.result));
            }
        }

        std::optional<std::string> fallback;
        if (auto const* value = nbt::find(tag, "fallback"); value && value->is_string()) {
            fallback = std::string(value->get<StringTag>());
        }

        return (*mTranslate)(std::string(key->get<StringTag>()), params, fallback);
    }

    static Style styleOf(CompoundTagVariant const& component) {
        return component.is_object() ? readStyle(component.get<CompoundTag>()) : Style{};
    }

    void emit(std::string_view text, Style const& style) {
        if (text.empty()) return;

        std::string codes = style.codes();
        if (codes != mCurrentCodes) {
            std::string const reset = std::string{kSection} + 'r';
            if (!mCurrentCodes.empty() && !codes.starts_with(reset)) {
                result += reset;
            }

            result += codes;

            mCurrentCodes = std::move(codes);
        }

        result += text;
    }
};

} // namespace

ll::Expected<> TextFormatter::validate(CompoundTagVariant const& component, std::string_view what) {
    if (component.is_string()) {
        std::string_view const raw     = component.get<StringTag>();
        std::string_view const trimmed = trimWhitespace(raw);
        if ((trimmed.starts_with('{') && trimmed.ends_with('}'))
            || (trimmed.starts_with('[') && trimmed.ends_with(']'))) {
            Json::Value  jsonVal;
            Json::Reader reader;
            if (reader.parse(std::string(trimmed), jsonVal, false)) {
                if (auto converted = nbt::fromJson(jsonVal)) {
                    return validate(*converted, what);
                }
            }
        }

        return {};
    }

    if (component.is_array()) {
        auto const& list = component.get<ListTag>();
        if (list.empty()) {
            return ll::makeStringError(fmt::format("{}: text component list must not be empty", what));
        }

        for (size_t i = 0; i < list.size(); ++i) {
            if (auto result = validate(CompoundTagVariant{list[i]}, fmt::format("{}[{}]", what, i)); !result) {
                return result;
            }
        }

        return {};
    }

    if (component.is_object()) {
        auto const& tag = component.get<CompoundTag>();
        if (auto const* extra = nbt::find(tag, "extra")) {
            if (!extra->is_array()) {
                return ll::makeStringError(fmt::format("{}.extra: expected a list", what));
            }

            if (auto result = validate(*extra, fmt::format("{}.extra", what)); !result) {
                return result;
            }
        }

        return {};
    }

    return ll::makeStringError(fmt::format("{}: expected a text component (string, compound or list)", what));
}

std::string TextFormatter::toLegacy(CompoundTagVariant const& component) {
    Flattener flattener;

    flattener.visit(component, Style{});
    return std::move(flattener.result);
}

std::string TextFormatter::toLegacy(CompoundTagVariant const& component, TranslationResolver const& translate) {
    Flattener flattener(&translate);
    flattener.visit(component, Style{});

    return std::move(flattener.result);
}

} // namespace companion
