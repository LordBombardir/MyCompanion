#include "companion/profile/ProfileResolver.h"

#include "companion/profile/PlayerProfileStore.h"

#include <algorithm>
#include <ll/api/utils/Base64Utils.h>
#include <mc/deps/json/Reader.h>
#include <mc/deps/json/Value.h>

namespace companion {

namespace {

std::optional<Json::Value> decodeProperty(std::string_view value) {
    // Validate before calling LL's decoder, which consumes four characters per iteration.
    if (value.empty() || value.size() > 1048576 || value.size() % 4 != 0) {
        return std::nullopt;
    }

    bool padding = false;

    size_t count = 0;
    for (unsigned char c : value) {
        if (c == '=') {
            padding = true;
            if (++count > 2) {
                return std::nullopt;
            }
        } else if (
            padding
            || !((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '+' || c == '/')
        ) {
            return std::nullopt;
        }
    }

    auto const json = ll::base64_utils::decode(value);

    Json::Reader reader;
    Json::Value  result;
    if (!reader.parse(json, result, false) || !result.isObject()) {
        return std::nullopt;
    }

    return result;
}

ResolvedProfileTexture cached(std::shared_ptr<CachedPlayerProfile const> record, std::string key, bool cape = false) {
    return {std::move(key), std::move(record), cape};
}

std::shared_ptr<CachedPlayerProfile const> findTexture(std::string const& url, bool cape) {
    auto& store = PlayerProfileStore::getInstance();

    auto lookup = [&](std::string_view key) -> std::shared_ptr<CachedPlayerProfile const> {
        auto record = store.findByTexture(key);
        if (!record) {
            return {};
        }

        auto const& aliases = cape ? record->mCapeAliases : record->mSkinAliases;
        return std::find(aliases.begin(), aliases.end(), key) != aliases.end() ? record : nullptr;
    };

    if (auto record = lookup(url)) {
        return record;
    }

    if (auto marker = url.find("/texture/"); marker != std::string::npos) {
        auto hash = std::string_view(url).substr(marker + 9);
        if (!hash.empty() && hash.find_first_not_of("0123456789abcdefABCDEF") == std::string_view::npos) {
            return lookup(hash);
        }
    }

    return {};
}

} // namespace

ProfileImage const* ResolvedProfileTexture::getImage() const {
    if (!mPlayer) {
        return nullptr;
    }

    auto const& image = mIsCape ? mPlayer->mCape : mPlayer->mSkin;
    return image.isValid() ? &image : nullptr;
}

ResolvedProfile ProfileResolver::resolve(Profile const& profile) {
    ResolvedProfile result;

    auto& store = PlayerProfileStore::getInstance();
    if (profile.isDynamic()) {
        auto player = profile.mId ? store.findById(*profile.mId) : store.findByName(*profile.mName);
        if (player && player->mSkin.isValid()) {
            result.mSkin  = cached(player, "uuid/" + player->mId);
            result.mCape  = cached(player, "cape/" + player->mId, true);
            result.mModel = player->mModel;
        }
    } else if (!profile.mProperties.empty()) {
        for (auto const& property : profile.mProperties) {
            auto decoded = decodeProperty(property.mValue);
            if (!decoded || !(*decoded)["textures"].isObject()) {
                continue;
            }

            auto const& textures = (*decoded)["textures"];
            // Bedrock supplies a skin and a cape, not a separate elytra image.
            // Never substitute the cape for an ELYTRA property.
            for (auto const& kind : {"SKIN", "CAPE"}) {
                auto const& texture = textures[kind];
                if (!texture.isObject() || !texture["url"].isString()) {
                    continue;
                }

                auto const url = texture["url"].asString("");

                auto player = findTexture(url, std::string_view(kind) == "CAPE");
                if (!player || !player->mSkin.isValid()) {
                    continue;
                }

                if (std::string_view(kind) == "SKIN") {
                    result.mSkin = cached(player, "property/skin/" + url);

                    auto const& metadata = texture["metadata"];

                    bool const slim =
                        metadata.isObject() && metadata["model"].isString() && metadata["model"].asString("") == "slim";
                    result.mModel = slim ? "slim" : "wide";
                } else if (std::string_view(kind) == "CAPE") {
                    result.mCape = cached(player, "property/cape/" + url, true);
                }
            }
        }
    }

    if (profile.mModel) {
        result.mModel = *profile.mModel;
    }

    return result;
}

} // namespace companion
