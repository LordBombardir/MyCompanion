#include "companion/profile/ProfileTextureAnimation.h"

#include "companion/component/util/NbtUtils.h"
#include "companion/profile/CachedPlayerProfile.h"

#include <mc/deps/nbt/ByteArrayTag.h>

#include <algorithm>

namespace companion {

bool ProfileTextureAnimation::isValid(ProfileImage const& atlas) const {
    return atlas.isValid() && mWidth > 0 && mHeight > 0 && mWidth <= atlas.mWidth && mHeight <= atlas.mHeight
        && mAtlasX <= atlas.mWidth - mWidth && mAtlasY <= atlas.mHeight - mHeight && mFrames >= 2
        && mFrames <= kMaxFrames
        && (mExpression == ProfileAnimationExpression::Linear
            || (mExpression == ProfileAnimationExpression::Blinking && mFrames % 2 == 0))
        && mRgba.size() <= kMaxBytes && mRgba.size() == static_cast<size_t>(mWidth) * mHeight * mFrames * 4;
}

bool ProfileTextureAnimation::applyFrame(ProfileImage& atlas, uint32_t frame) const {
    if (!isValid(atlas) || frame >= mFrames) {
        return false;
    }

    size_t const stride = static_cast<size_t>(mWidth) * 4;
    auto const*  source = mRgba.data() + frame * mHeight * stride;

    for (uint32_t row = 0; row < mHeight; ++row) {
        auto* target = atlas.mRgba.data() + (static_cast<size_t>(mAtlasY + row) * atlas.mWidth + mAtlasX) * 4;
        std::copy_n(source + row * stride, stride, target);
    }

    return true;
}

CompoundTag ProfileTextureAnimation::toNbt() const {
    CompoundTag tag;
    tag["width"]      = static_cast<int>(mWidth);
    tag["height"]     = static_cast<int>(mHeight);
    tag["frames"]     = static_cast<int>(mFrames);
    tag["atlas_x"]    = static_cast<int>(mAtlasX);
    tag["atlas_y"]    = static_cast<int>(mAtlasY);
    tag["expression"] = static_cast<int>(mExpression);
    tag["rgba"]       = CompoundTagVariant(ByteArrayTag(mRgba));
    return tag;
}

void ProfileTextureAnimation::writeAll(CompoundTag& tag, std::span<ProfileTextureAnimation const> animations) {
    if (animations.empty()) {
        return;
    }

    std::vector<CompoundTagVariant> list;
    for (auto const& animation : animations) {
        list.emplace_back(animation.toNbt());
    }

    tag["skin_animations"] = CompoundTagVariant(ListTag(std::move(list)));
}

std::optional<std::vector<ProfileTextureAnimation>>
ProfileTextureAnimation::readAll(CompoundTag const& tag, ProfileImage const& atlas) {
    std::vector<ProfileTextureAnimation> result;

    auto const* field = nbt::find(tag, "skin_animations");
    if (!field) {
        return result;
    }

    if (!field->is_array() || field->get<ListTag>().size() > 3) {
        return std::nullopt;
    }

    size_t bytes = 0;
    for (auto const& value : field->get<ListTag>()) {
        if (!value.is_object()) {
            return std::nullopt;
        }

        auto const& entry = value.get<CompoundTag>();

        ProfileTextureAnimation animation;
        for (auto const& [name, target] : {
                 std::pair{"width",   &animation.mWidth },
                 {"height",  &animation.mHeight},
                 {"frames",  &animation.mFrames},
                 {"atlas_x", &animation.mAtlasX},
                 {"atlas_y", &animation.mAtlasY},
        }) {
            auto const* part = nbt::find(entry, name);
            if (!part) {
                return std::nullopt;
            }

            auto integer = nbt::toInt(*part, name, 0, 1024);
            if (!integer) {
                return std::nullopt;
            }

            *target = static_cast<uint32_t>(*integer);
        }

        auto const* expression = nbt::find(entry, "expression");
        auto const* rgba       = nbt::find(entry, "rgba");
        if (!expression || !rgba || rgba->getId() != Tag::ByteArray) {
            return std::nullopt;
        }

        auto        mode    = nbt::toInt(*expression, "expression", 0, 1);
        auto const& pixels  = rgba->get<ByteArrayTag>();
        bytes              += pixels.size();
        if (!mode || bytes > kMaxBytes) {
            return std::nullopt;
        }

        animation.mExpression = static_cast<ProfileAnimationExpression>(*mode);
        animation.mRgba.assign(pixels.begin(), pixels.end());

        if (!animation.isValid(atlas)) {
            return std::nullopt;
        }

        for (auto const& previous : result) {
            if (animation.mAtlasX < previous.mAtlasX + previous.mWidth
                && previous.mAtlasX < animation.mAtlasX + animation.mWidth
                && animation.mAtlasY < previous.mAtlasY + previous.mHeight
                && previous.mAtlasY < animation.mAtlasY + animation.mHeight) {
                return std::nullopt;
            }
        }

        result.push_back(std::move(animation));
    }

    return result;
}

} // namespace companion
