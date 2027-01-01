#include "companion/component/structs/FireworkExplosion.h"

#include "companion/component/util/ColorUtils.h"
#include "companion/component/util/NbtUtils.h"

#include <mc/deps/nbt/ByteArrayTag.h>
#include <mc/deps/nbt/IntArrayTag.h>

#include <array>
#include <limits>
#include <string_view>

namespace companion {

static constexpr std::array<std::string_view, 5> FireworkShapes =
    {"small_ball", "large_ball", "star", "creeper", "burst"};

// Client 26.51.1, native firework palette at RVA 0xE81DF80: ItemColor/RGB pairs.
// Order is black..white, not Java's white..black dye order.
static constexpr std::array<std::uint32_t, 16> NativeFireworkColors = {
    0x1D1D21,
    0xB02E26,
    0x5E7C16,
    0x835432,
    0x3C44AA,
    0x8932B8,
    0x169C9C,
    0x9D9D97,
    0x474F52,
    0xF38BAA,
    0x80C71F,
    0xFED83D,
    0x3AB3DA,
    0xC74EBD,
    0xF9801D,
    0xF0F0F0,
};

static ll::Expected<std::vector<std::uint32_t>> parseColors(CompoundTagVariant const& raw) {
    std::vector<std::uint32_t> result;
    if (raw.getId() == Tag::IntArray) {
        for (int rgb : raw.get<IntArrayTag>()) {
            result.push_back(static_cast<std::uint32_t>(rgb) & 0xFFFFFFu);
        }

        return result;
    }

    if (!raw.is_array()) {
        return ll::makeStringError("colors: expected a list of RGB colors or an int array");
    }

    for (auto const& entry : raw.get<ListTag>()) {
        auto rgb = color::normalizeRgb(entry);
        if (!rgb) {
            return ll::forwardError(rgb.error());
        }

        result.push_back(*rgb);
    }

    return result;
}

static ByteArrayTag nativeColors(std::vector<std::uint32_t> const& colors) {
    ByteArrayTag result;
    for (auto rgb : colors) {
        result.push_back(FireworkExplosion::closestNativeColor(rgb));
    }

    return result;
}

ll::Expected<FireworkExplosion> FireworkExplosion::parse(CompoundTagVariant const& raw) {
    if (!raw.is_object()) {
        return ll::makeStringError("expected a firework explosion compound");
    }

    auto const& tag = raw.get<CompoundTag>();
    for (auto const& [key, value] : tag.mTags) {
        if (key != "shape" && key != "colors" && key != "fade_colors" && key != "has_trail" && key != "has_twinkle") {
            return ll::makeStringError("unknown firework explosion field: " + key);
        }
    }

    FireworkExplosion result;
    if (auto const* shape = nbt::find(tag, "shape")) {
        auto name = nbt::toString(*shape, "shape");
        if (!name) {
            return ll::forwardError(name.error());
        }

        bool found = false;
        for (std::size_t index = 0; index < FireworkShapes.size(); ++index) {
            if (*name == FireworkShapes[index]) {
                result.mShape = static_cast<FireworkShape>(index);
                found         = true;
                break;
            }
        }

        if (!found) {
            return ll::makeStringError("shape: expected small_ball, large_ball, star, creeper or burst");
        }
    }

    if (auto const* colors = nbt::find(tag, "colors")) {
        auto parsed = parseColors(*colors);
        if (!parsed) return ll::forwardError(parsed.error());

        result.mColors = std::move(*parsed);
    }

    if (auto const* colors = nbt::find(tag, "fade_colors")) {
        auto parsed = parseColors(*colors);
        if (!parsed) return ll::forwardError(parsed.error());

        result.mFadeColors = std::move(*parsed);
    }

    if (auto const* trail = nbt::find(tag, "has_trail")) {
        auto parsed = nbt::toBool(*trail, "has_trail");
        if (!parsed) return ll::forwardError(parsed.error());

        result.mHasTrail = *parsed;
    }

    if (auto const* twinkle = nbt::find(tag, "has_twinkle")) {
        auto parsed = nbt::toBool(*twinkle, "has_twinkle");
        if (!parsed) return ll::forwardError(parsed.error());

        result.mHasTwinkle = *parsed;
    }

    return result;
}

CompoundTag FireworkExplosion::toNbt() const {
    CompoundTag result;
    result["shape"] = std::string(FireworkShapes[static_cast<std::size_t>(mShape)]);

    IntArrayTag colors;
    for (auto rgb : mColors) colors.push_back(static_cast<int>(rgb));

    IntArrayTag fades;
    for (auto rgb : mFadeColors) fades.push_back(static_cast<int>(rgb));

    result["colors"]      = std::move(colors);
    result["fade_colors"] = std::move(fades);
    result["has_trail"]   = mHasTrail;
    result["has_twinkle"] = mHasTwinkle;
    return result;
}

CompoundTag FireworkExplosion::toBedrockNbt() const {
    CompoundTag result;
    result["FireworkType"]    = ByteTag{static_cast<std::uint8_t>(mShape)};
    result["FireworkColor"]   = nativeColors(mColors);
    result["FireworkFade"]    = nativeColors(mFadeColors);
    result["FireworkTrail"]   = mHasTrail;
    result["FireworkFlicker"] = mHasTwinkle;
    return result;
}

std::uint8_t FireworkExplosion::closestNativeColor(std::uint32_t rgb) {
    auto const distance = [rgb](std::uint32_t candidate) {
        int sum = 0;
        for (unsigned shift : {0u, 8u, 16u}) {
            int const difference =
                static_cast<int>((rgb >> shift) & 255u) - static_cast<int>((candidate >> shift) & 255u);
            sum += difference * difference;
        }

        return sum;
    };

    int best = std::numeric_limits<int>::max();

    std::uint8_t result = 0;
    for (std::uint8_t index = 0; index < NativeFireworkColors.size(); ++index) {
        int const current = distance(NativeFireworkColors[index]);
        if (current < best) {
            best   = current;
            result = index;
        }
    }

    return result;
}

std::uint32_t FireworkExplosion::displayColor() const {
    if (mColors.empty()) return 0x8A8A8Au;
    std::uint64_t red = 0, green = 0, blue = 0;
    for (auto rgb : mColors) {
        auto const native = NativeFireworkColors[closestNativeColor(rgb)];

        red   += (native >> 16) & 255u;
        green += (native >> 8) & 255u;
        blue  += native & 255u;
    }

    return static_cast<std::uint32_t>(
        ((red / mColors.size()) << 16) | ((green / mColors.size()) << 8) | (blue / mColors.size())
    );
}

} // namespace companion
