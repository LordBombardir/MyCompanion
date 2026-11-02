#include "companion/component/structs/EntityData.h"

#include "companion/component/util/Identifier.h"
#include "companion/component/util/NbtUtils.h"

namespace companion {

ll::Expected<EntityData> EntityData::parse(CompoundTagVariant const& raw) {
    if (!raw.is_object()) return ll::makeStringError("entity_data: expected a compound");

    auto const& tag = raw.get<CompoundTag>();
    auto const* id  = nbt::find(tag, "id");
    if (!id || !id->is_string()) return ll::makeStringError("entity_data.id: an entity identifier is required");

    std::string name = id->get<StringTag>();
    if (!Identifier::isValid(name)) return ll::makeStringError("entity_data.id: invalid entity identifier");
    if (name.find(':') == std::string::npos) name.insert(0, "minecraft:");

    EntityData result{std::move(name), tag};
    result.mData.mTags.erase("id");
    return result;
}

bool EntityData::matches(std::string_view actorId) const {
    if (!Identifier::isValid(actorId)) return false;
    return actorId.find(':') == std::string_view::npos ? mId == "minecraft:" + std::string(actorId) : mId == actorId;
}

CompoundTag EntityData::toNbt() const {
    auto result  = mData;
    result["id"] = mId;
    return result;
}

} // namespace companion
