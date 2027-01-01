#include "companion/component/structs/InteractAnimation.h"

#include "companion/component/util/NbtUtils.h"

#include <limits>
#include <string>

namespace companion {

ll::Expected<InteractAnimation> InteractAnimation::parse(CompoundTagVariant const& raw) {
    if (!raw.is_object()) return ll::makeStringError("interact_animation: expected a compound");

    auto const& tag = raw.get<CompoundTag>();
    for (auto const& [key, value] : tag.mTags) {
        if (key != "type" && key != "duration") {
            return ll::makeStringError("interact_animation: unknown field " + key);
        }
    }

    InteractAnimation result;
    if (auto const* type = nbt::find(tag, "type")) {
        auto name = nbt::toString(*type, "interact_animation.type");
        if (!name) return ll::forwardError(name.error());

        if (*name == "whack") result.mType = InteractAnimationType::Whack;
        else if (*name == "stab") result.mType = InteractAnimationType::Stab;
        else if (*name == "none") result.mType = InteractAnimationType::None;
        else return ll::makeStringError("interact_animation.type: expected whack, stab or none");
    }

    if (auto const* duration = nbt::find(tag, "duration")) {
        if (!duration->is_number_integer()) {
            return ll::makeStringError("interact_animation.duration: expected a positive integer");
        }

        auto ticks = nbt::toInt(*duration, "interact_animation.duration", 1, std::numeric_limits<int>::max());
        if (!ticks) {
            return ll::forwardError(ticks.error());
        }

        result.mDuration = *ticks;
    }

    return result;
}

CompoundTag InteractAnimation::toNbt() const {
    CompoundTag result;
    switch (mType) {
    case InteractAnimationType::Whack:
        result["type"] = "whack";
        break;
    case InteractAnimationType::Stab:
        result["type"] = "stab";
        break;
    case InteractAnimationType::None:
        result["type"] = "none";
        break;
    }

    result["duration"] = mDuration;
    return result;
}

} // namespace companion
