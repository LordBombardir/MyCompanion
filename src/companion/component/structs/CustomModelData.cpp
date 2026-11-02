#include "companion/component/structs/CustomModelData.h"

#include "companion/component/util/ColorUtils.h"
#include "companion/component/util/NbtUtils.h"

#include <mc/deps/nbt/ByteArrayTag.h>
#include <mc/deps/nbt/IntArrayTag.h>

#include <cmath>

namespace companion {

CompoundTag CustomModelData::toNbt() const {
    CompoundTag result;

    std::vector<CompoundTagVariant> floats;
    for (auto value : mFloats) floats.emplace_back(FloatTag{value});

    result["floats"] = ListTag{std::move(floats)};

    ByteArrayTag flags;
    for (auto value : mFlags) flags.push_back(value ? 1 : 0);

    result["flags"] = std::move(flags);

    std::vector<CompoundTagVariant> strings;
    for (auto const& value : mStrings) strings.emplace_back(StringTag{value});

    result["strings"] = ListTag{std::move(strings)};

    IntArrayTag colors;
    for (auto value : mColors) colors.push_back(static_cast<int>(value));

    result["colors"] = std::move(colors);
    return result;
}

ll::Expected<CustomModelData> CustomModelData::parse(CompoundTagVariant const& raw) {
    if (!raw.is_object()) return ll::makeStringError("custom_model_data: expected a compound");

    auto const& data = raw.get<CompoundTag>();

    CustomModelData result;
    for (auto const& [key, value] : data.mTags) {
        auto const path = "custom_model_data." + key;
        if (key == "flags" && value.getId() == Tag::ByteArray) {
            for (auto flag : value.get<ByteArrayTag>()) {
                if (flag > 1) {
                    return ll::makeStringError(path + ": expected booleans");
                }

                result.mFlags.push_back(flag != 0);
            }

            continue;
        }

        if (key == "colors" && value.getId() == Tag::IntArray) {
            for (auto packed : value.get<IntArrayTag>()) {
                result.mColors.push_back(static_cast<std::uint32_t>(packed) & 0xFFFFFFu);
            }

            continue;
        }

        if (key != "floats" && key != "flags" && key != "strings" && key != "colors") {
            return ll::makeStringError("custom_model_data: unknown field " + key);
        }

        if (!value.is_array()) {
            return ll::makeStringError(path + ": expected a list");
        }

        for (auto const& element : value.get<ListTag>()) {
            if (key == "floats") {
                auto number = nbt::toFloat(element, path);
                if (!number) return ll::forwardError(number.error());

                if (!std::isfinite(*number)) {
                    return ll::makeStringError(path + ": expected finite floats");
                }

                result.mFloats.push_back(*number);
            } else if (key == "flags") {
                auto flag = nbt::toBool(element, path);
                if (!flag) return ll::forwardError(flag.error());

                result.mFlags.push_back(*flag);
            } else if (key == "strings") {
                auto text = nbt::toString(element, path);
                if (!text) return ll::forwardError(text.error());

                result.mStrings.push_back(std::move(*text));
            } else {
                auto rgb = color::normalizeRgb(element);
                if (!rgb) return ll::forwardError(rgb.error());

                result.mColors.push_back(*rgb);
            }
        }
    }

    return result;
}

} // namespace companion
