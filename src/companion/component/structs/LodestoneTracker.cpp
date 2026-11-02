#include "companion/component/structs/LodestoneTracker.h"

#include "companion/component/util/Identifier.h"
#include "companion/component/util/NbtUtils.h"

#include <mc/deps/nbt/IntArrayTag.h>

#include <algorithm>
#include <limits>

namespace companion {

namespace {

ll::Expected<std::array<int, 3>> parsePosition(CompoundTagVariant const& raw) {
    std::array<int, 3> result{};

    if (raw.getId() == Tag::IntArray) {
        auto const& array = raw.get<IntArrayTag>();
        if (array.size() != result.size()) return ll::makeStringError("target.pos: expected exactly three coordinates");

        std::copy(array.begin(), array.end(), result.begin());
        return result;
    }

    if (!raw.is_array() || raw.get<ListTag>().size() != result.size()) {
        return ll::makeStringError("target.pos: expected an int array or a list of three integers");
    }

    auto const& list = raw.get<ListTag>();
    for (size_t i = 0; i < result.size(); ++i) {
        if (!list[i].is_number_integer()) return ll::makeStringError("target.pos: coordinates must be integers");

        auto value =
            nbt::toInt(list[i], "target.pos", std::numeric_limits<int>::min(), std::numeric_limits<int>::max());
        if (!value) return ll::forwardError(value.error());

        result[i] = *value;
    }

    return result;
}

} // namespace

ll::Expected<LodestoneTracker> LodestoneTracker::parse(CompoundTagVariant const& raw) {
    if (!raw.is_object()) return ll::makeStringError("lodestone_tracker: expected a compound");

    auto const& tag = raw.get<CompoundTag>();
    for (auto const& [key, value] : tag.mTags) {
        if (key != "target" && key != "tracked") {
            return ll::makeStringError("lodestone_tracker: unknown field " + key);
        }
    }

    LodestoneTracker result;
    if (auto const* tracked = nbt::find(tag, "tracked")) {
        auto value = nbt::toBool(*tracked, "tracked");
        if (!value) return ll::forwardError(value.error());

        result.mTracked = *value;
    }

    if (auto const* target = nbt::find(tag, "target")) {
        if (!target->is_object()) return ll::makeStringError("target: expected a compound");

        auto const& fields = target->get<CompoundTag>();
        for (auto const& [key, value] : fields.mTags) {
            if (key != "pos" && key != "dimension") {
                return ll::makeStringError("target: unknown field " + key);
            }
        }

        auto const* rawPosition  = nbt::find(fields, "pos");
        auto const* rawDimension = nbt::find(fields, "dimension");
        if (!rawPosition || !rawDimension || !rawDimension->is_string()) {
            return ll::makeStringError("target: pos and a dimension identifier are required");
        }

        auto position = parsePosition(*rawPosition);
        if (!position) return ll::forwardError(position.error());

        std::string dimension = rawDimension->get<StringTag>();
        if (!Identifier::isValid(dimension)) return ll::makeStringError("target.dimension: invalid identifier");

        if (dimension.find(':') == std::string::npos) dimension.insert(0, "minecraft:");
        result.mTarget = Target{*position, std::move(dimension)};
    }

    return result;
}

CompoundTag LodestoneTracker::toNbt() const {
    CompoundTag result;

    result["tracked"] = mTracked;
    if (mTarget) {
        CompoundTag target;
        target["pos"]       = IntArrayTag{mTarget->mPos[0], mTarget->mPos[1], mTarget->mPos[2]};
        target["dimension"] = mTarget->mDimension;
        result["target"]    = std::move(target);
    }

    return result;
}

} // namespace companion
