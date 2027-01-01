#include "companion/component/util/NbtUtils.h"

#include <mc/deps/json/Reader.h>
#include <mc/deps/json/Value.h>
#include <mc/deps/json/ValueType.h>
#include <mc/deps/nbt/ByteArrayTag.h>
#include <mc/deps/nbt/IntArrayTag.h>

#include <fmt/format.h>

#include <cctype>
#include <cmath>
#include <limits>
#include <vector>

namespace companion::nbt {

std::string_view trimWhitespace(std::string_view text) {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) {
        text.remove_prefix(1);
    }

    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
        text.remove_suffix(1);
    }

    return text;
}

std::optional<double> asNumber(CompoundTagVariant const& value) {
    switch (value.getId()) {
    case Tag::Byte:
        return static_cast<double>(value.get<ByteTag>().data);
    case Tag::Short:
        return static_cast<double>(value.get<ShortTag>().data);
    case Tag::Int:
        return static_cast<double>(value.get<IntTag>().data);
    case Tag::Int64:
        return static_cast<double>(value.get<Int64Tag>().data);
    case Tag::Float:
        return static_cast<double>(value.get<FloatTag>().data);
    case Tag::Double:
        return value.get<DoubleTag>().data;
    default:
        return std::nullopt;
    }
}

std::optional<std::int64_t> asInteger(CompoundTagVariant const& value) {
    switch (value.getId()) {
    case Tag::Byte:
        return value.get<ByteTag>().data;
    case Tag::Short:
        return value.get<ShortTag>().data;
    case Tag::Int:
        return value.get<IntTag>().data;
    case Tag::Int64:
        return value.get<Int64Tag>().data;
    case Tag::Float:
    case Tag::Double: {
        double const number = *asNumber(value);

        double integral{};
        if (std::modf(number, &integral) == 0.0 && number >= -9.2e18 && number <= 9.2e18) {
            return static_cast<std::int64_t>(number);
        }

        return std::nullopt;
    }
    default:
        return std::nullopt;
    }
}

ll::Expected<int> toInt(CompoundTagVariant const& value, std::string_view what, std::int64_t min, std::int64_t max) {
    auto const integer = asInteger(value);
    if (!integer) {
        return ll::makeStringError(fmt::format("{}: expected an integer", what));
    }
    if (*integer < min || *integer > max) {
        return ll::makeStringError(fmt::format("{}: value {} is out of range [{}, {}]", what, *integer, min, max));
    }

    return static_cast<int>(*integer);
}

ll::Expected<float> toFloat(CompoundTagVariant const& value, std::string_view what) {
    auto const number = asNumber(value);
    if (!number) {
        return ll::makeStringError(fmt::format("{}: expected a number", what));
    }

    return static_cast<float>(*number);
}

ll::Expected<bool> toBool(CompoundTagVariant const& value, std::string_view what) {
    auto const integer = value.is_number_integer() ? asInteger(value) : std::nullopt;
    if (!integer || (*integer != 0 && *integer != 1)) {
        return ll::makeStringError(fmt::format("{}: expected a boolean", what));
    }

    return *integer == 1;
}

ll::Expected<std::string> toString(CompoundTagVariant const& value, std::string_view what) {
    if (!value.is_string()) {
        return ll::makeStringError(fmt::format("{}: expected a string", what));
    }

    return std::string{value.get<StringTag>()};
}

CompoundTagVariant const* find(CompoundTag const& tag, std::string_view key) {
    auto const it = tag.mTags.find(key);
    return it == tag.mTags.end() ? nullptr : &it->second;
}

static ll::Expected<CompoundTagVariant> listFromJson(Json::Value const& value) {
    std::vector<CompoundTagVariant> elements;
    elements.reserve(value.size());

    bool sameType   = true;
    bool allNumeric = true;
    for (uint i = 0; i < value.size(); ++i) {
        auto element = fromJson(value[static_cast<int>(i)]);
        if (!element) {
            return ll::makeStringError(fmt::format("[{}]: {}", i, element.error().message()));
        }

        if (!elements.empty() && element->getId() != elements.front().getId()) {
            sameType = false;
        }

        allNumeric = allNumeric && element->is_number();
        elements.push_back(std::move(*element));
    }

    if (!sameType) {
        if (!allNumeric) {
            return ll::makeStringError("list elements must have the same type");
        }

        for (auto& element : elements) {
            element = CompoundTagVariant{DoubleTag{*asNumber(element)}};
        }
    }

    CompoundTagVariant list = CompoundTagVariant::array();
    for (auto& element : elements) {
        list.push_back(std::move(element));
    }

    return list;
}

ll::Expected<CompoundTagVariant> fromJson(Json::Value const& value) {
    using Json::ValueType;
    switch (value.type()) {
    case ValueType::BooleanValue:
        return CompoundTagVariant{value.asBool(false)};
    case ValueType::IntValue: {
        auto const integer = value.asInt64();
        if (integer >= std::numeric_limits<int>::min() && integer <= std::numeric_limits<int>::max()) {
            return CompoundTagVariant{IntTag{static_cast<int>(integer)}};
        }
        return CompoundTagVariant{Int64Tag{static_cast<std::int64_t>(integer)}};
    }
    case ValueType::UintValue: {
        auto const integer = value.asUInt64();
        if (integer <= static_cast<std::uint64_t>(std::numeric_limits<int>::max())) {
            return CompoundTagVariant{IntTag{static_cast<int>(integer)}};
        }
        if (integer <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
            return CompoundTagVariant{Int64Tag{static_cast<std::int64_t>(integer)}};
        }
        return ll::makeStringError("integer is too large");
    }
    case ValueType::RealValue:
        return CompoundTagVariant{DoubleTag{value.asDouble(0.0)}};
    case ValueType::StringValue:
        return CompoundTagVariant{value.asString("")};
    case ValueType::ArrayValue:
        return listFromJson(value);
    case ValueType::ObjectValue: {
        CompoundTagVariant object = CompoundTagVariant::object();

        auto& tag = object.get<CompoundTag>();
        for (auto const& name : value.getMemberNames()) {
            auto child = fromJson(value[name]);
            if (!child) {
                return ll::makeStringError(fmt::format("{}: {}", name, child.error().message()));
            }

            tag[name] = std::move(*child);
        }

        return object;
    }
    case ValueType::NullValue:
    default:
        return ll::makeStringError("null values are not supported");
    }
}

std::optional<CompoundTagVariant> tryParseJson(std::string_view text) {
    auto const trimmed = trimWhitespace(text);
    if (!((trimmed.starts_with('{') && trimmed.ends_with('}'))
          || (trimmed.starts_with('[') && trimmed.ends_with(']')))) {
        return std::nullopt;
    }

    Json::Reader reader;
    Json::Value  jsonValue;
    if (!reader.parse(std::string{trimmed}, jsonValue, false)) {
        return std::nullopt;
    }

    if (!jsonValue.isObject() && !jsonValue.isArray()) {
        return std::nullopt;
    }

    auto converted = fromJson(jsonValue);
    if (!converted) {
        return std::nullopt;
    }

    return std::move(*converted);
}

Json::Value toJson(CompoundTagVariant const& tag) {
    switch (tag.getId()) {
    case Tag::Byte:
        return Json::Value(tag.get<ByteTag>().data);
    case Tag::Short:
        return Json::Value(tag.get<ShortTag>().data);
    case Tag::Int:
        return Json::Value(tag.get<IntTag>().data);
    case Tag::Int64:
        return Json::Value(static_cast<Json::Value::Int64>(tag.get<Int64Tag>().data));
    case Tag::Float:
        return Json::Value(tag.get<FloatTag>().data);
    case Tag::Double:
        return Json::Value(tag.get<DoubleTag>().data);
    case Tag::String:
        return Json::Value(std::string{tag.get<StringTag>()});
    case Tag::List: {
        Json::Value arr(Json::ValueType::ArrayValue);
        for (auto const& item : tag.get<ListTag>()) {
            arr.append(toJson(CompoundTagVariant(item)));
        }

        return arr;
    }
    case Tag::Compound:
        return toJson(tag.get<CompoundTag>());
    case Tag::ByteArray: {
        Json::Value arr(Json::ValueType::ArrayValue);
        for (auto const b : tag.get<ByteArrayTag>()) {
            arr.append(Json::Value(static_cast<int>(b)));
        }

        return arr;
    }
    case Tag::IntArray: {
        Json::Value arr(Json::ValueType::ArrayValue);
        for (auto const i : tag.get<IntArrayTag>()) {
            arr.append(Json::Value(i));
        }

        return arr;
    }
    default:
        return Json::Value();
    }
}

Json::Value toJson(CompoundTag const& tag) {
    Json::Value obj(Json::ValueType::ObjectValue);
    for (auto const& [key, val] : tag.mTags) {
        obj[std::string(key)] = toJson(val);
    }

    return obj;
}

} // namespace companion::nbt
