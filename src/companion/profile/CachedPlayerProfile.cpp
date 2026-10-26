#include "companion/profile/CachedPlayerProfile.h"

#include "companion/component/util/NbtUtils.h"
#include "companion/profile/ProfileGeometry.h"

#include <mc/deps/nbt/ByteArrayTag.h>
#include <mc/platform/UUID.h>

namespace companion {

bool ProfileImage::isValid() const {
    return mWidth > 0 && mHeight > 0 && mWidth <= 1024 && mHeight <= 1024
        && mRgba.size() == static_cast<size_t>(mWidth) * mHeight * 4;
}

CompoundTag ProfileImage::toNbt() const {
    CompoundTag tag;
    tag["width"]  = static_cast<int>(mWidth);
    tag["height"] = static_cast<int>(mHeight);
    tag["rgba"]   = CompoundTagVariant(ByteArrayTag(mRgba));
    return tag;
}

std::optional<ProfileImage> ProfileImage::fromNbt(CompoundTag const& tag) {
    auto const* width  = nbt::find(tag, "width");
    auto const* height = nbt::find(tag, "height");
    auto const* pixels = nbt::find(tag, "rgba");
    if (!width || !height || !pixels || pixels->getId() != Tag::ByteArray) {
        return std::nullopt;
    }

    auto w = nbt::toInt(*width, "width", 1, 1024);
    auto h = nbt::toInt(*height, "height", 1, 1024);
    if (!w || !h) {
        return std::nullopt;
    }

    auto const& data = pixels->get<ByteArrayTag>();
    if (data.size() != static_cast<size_t>(*w) * *h * 4) {
        return std::nullopt;
    }

    return ProfileImage{
        static_cast<uint32_t>(*w),
        static_cast<uint32_t>(*h),
        {data.begin(), data.end()}
    };
}

CompoundTag CachedPlayerProfile::toNbt() const {
    CompoundTag tag;
    tag["schema_version"] = 3;
    tag["id"]             = mId;
    tag["name"]           = mName;
    tag["model"]          = mModel;
    if (!mGeometry.empty()) {
        tag["geometry"] = mGeometry;
    }

    if (mSkin.isValid()) {
        tag["skin"] = mSkin.toNbt();
        ProfileTextureAnimation::writeAll(tag, mAnimations);
    }

    if (mCape.isValid()) {
        tag["cape"] = mCape.toNbt();
    }

    std::vector<CompoundTagVariant> aliases;
    for (auto const& alias : mSkinAliases) {
        aliases.emplace_back(StringTag(alias));
    }

    tag["skin_aliases"] = CompoundTagVariant(ListTag(std::move(aliases)));

    std::vector<CompoundTagVariant> capeAliases;
    for (auto const& alias : mCapeAliases) {
        capeAliases.emplace_back(StringTag(alias));
    }

    tag["cape_aliases"] = CompoundTagVariant(ListTag(std::move(capeAliases)));
    return tag;
}

std::optional<CachedPlayerProfile> CachedPlayerProfile::fromNbt(CompoundTag const& tag) {
    auto const* id     = nbt::find(tag, "id");
    auto const* name   = nbt::find(tag, "name");
    auto const* schema = nbt::find(tag, "schema_version");
    if (!id || !name || !schema || (nbt::asInteger(*schema) < 1 || nbt::asInteger(*schema) > 3) || !id->is_string()
        || !name->is_string()) {
        return std::nullopt;
    }

    auto uuid = mce::UUID::tryFromString(id->get<StringTag>());
    if (!uuid) {
        return std::nullopt;
    }

    CachedPlayerProfile result;
    result.mId   = uuid->asString();
    result.mName = name->get<StringTag>();

    if (auto const* geometry = nbt::find(tag, "geometry");
        geometry && geometry->is_string() && ProfileGeometry::read(geometry->get<StringTag>())) {
        result.mGeometry = geometry->get<StringTag>();
    }

    if (auto const* model = nbt::find(tag, "model"); model && model->is_string() && model->get<StringTag>() == "wide") {
        result.mModel = "wide";
    }

    for (auto const& key : {"skin", "cape"}) {
        if (auto const* image = nbt::find(tag, key); image && image->is_object()) {
            if (auto parsed = ProfileImage::fromNbt(image->get<CompoundTag>())) {
                (key == std::string_view("skin") ? result.mSkin : result.mCape) = std::move(*parsed);
            }
        }
    }

    auto animations = ProfileTextureAnimation::readAll(tag, result.mSkin);
    if (!animations) {
        return std::nullopt;
    }

    result.mAnimations = std::move(*animations);

    if (auto const* aliases = nbt::find(tag, "skin_aliases"); aliases && aliases->is_array()) {
        for (auto const& alias : aliases->get<ListTag>()) {
            if (alias.is_string()) {
                result.mSkinAliases.emplace_back(alias.get<StringTag>());
            }
        }
    }

    if (auto const* aliases = nbt::find(tag, "cape_aliases"); aliases && aliases->is_array()) {
        for (auto const& alias : aliases->get<ListTag>()) {
            if (alias.is_string()) {
                result.mCapeAliases.emplace_back(alias.get<StringTag>());
            }
        }
    }

    return result;
}

} // namespace companion
