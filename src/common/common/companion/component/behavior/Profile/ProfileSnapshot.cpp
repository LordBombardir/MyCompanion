#include "companion/component/behavior/Profile/ProfileSnapshot.h"

#include "companion/Main.h"
#include "companion/component/behavior/Profile/ProfileRuntime.h"
#include "companion/component/behavior/Profile/ProfileSync.h"
#include "companion/component/types/ProfileComponent.h"
#include "companion/profile/PlayerProfileStore.h"

#include <ll/api/utils/Base64Utils.h>
#include <mc/deps/json/Value.h>

namespace companion {

CompoundTagVariant ProfileSnapshot::prepare(CompoundTagVariant const& value) {
    auto profile = ProfileComponent::decode(value);
    if (!profile || profile->mSync || !profile->hasPlayerReference() || !isProfileRuntimeEnabled()
        || !ensureServerProfileStore()) {
        return value;
    }

    auto& store = PlayerProfileStore::getInstance();

    auto player = profile->mId ? store.findById(*profile->mId) : store.findByName(*profile->mName);
    if (!player || !player->mSkin.isValid()) {
        return value;
    }

    auto snapshot = store.createSnapshot(*player);
    if (!snapshot) {
        Main::getInstance().getSelf().getLogger().warn("Player profile snapshot: {}", snapshot.error().message());
        return value;
    }

    Json::Value property(Json::ValueType::ObjectValue);
    property["textures"]["SKIN"]["url"]               = *snapshot;
    property["textures"]["SKIN"]["metadata"]["model"] = player->mModel;
    if (player->mCape.isValid()) {
        property["textures"]["CAPE"]["url"] = *snapshot;
    }

    CompoundTag entry;
    entry["name"]  = "textures";
    entry["value"] = ll::base64_utils::encode(property.toStyledString());

    auto result = value.get<CompoundTag>();

    result["properties"] = ListTag(std::vector<CompoundTagVariant>{CompoundTagVariant(std::move(entry))});
    return CompoundTagVariant(std::move(result));
}

} // namespace companion
