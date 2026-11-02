#include "companion/component/behavior/EntityData/EntityDataBehavior.h"

#include <algorithm>
#include <array>

namespace companion {

namespace {

bool isIdentityField(std::string_view name) {
    // Java id/UUID/Passengers and their native Bedrock counterparts. Other
    // fields, including position, owner and nested item data, retain native semantics.
    constexpr std::array<std::string_view, 8>
        kReserved{"id", "identifier", "UUID", "UUIDMost", "UUIDLeast", "UniqueID", "Passengers", "LinksTag"};
    return std::find(kReserved.begin(), kReserved.end(), name) != kReserved.end();
}

void mergeInto(CompoundTag& destination, CompoundTag const& source, bool root) {
    for (auto const& [key, value] : source.mTags) {
        if (root && isIdentityField(key)) continue;
        auto found = destination.mTags.find(key);

        if (value.is_object() && found != destination.mTags.end() && found->second.is_object()) {
            mergeInto(found->second.get<CompoundTag>(), value.get<CompoundTag>(), false);
        } else {
            destination[key] = value;
        }
    }
}

} // namespace

std::optional<CompoundTag>
EntityDataBehavior::merge(std::string_view actorId, CompoundTag const& saved, EntityData const& data) {
    if (!data.matches(actorId)) return std::nullopt;

    auto result = saved;
    mergeInto(result, data.mData, true);
    return result;
}

} // namespace companion
