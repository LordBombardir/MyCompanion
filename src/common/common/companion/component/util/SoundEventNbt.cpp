#include "companion/component/util/SoundEventNbt.h"

#include "companion/component/util/Identifier.h"
#include "companion/component/util/NbtUtils.h"

#include <cmath>

namespace companion {

ll::Expected<SoundEvent> SoundEventNbt::parse(CompoundTagVariant const& raw) {
    CompoundTagVariant const* id = &raw;

    std::optional<float> range;
    if (raw.is_object()) {
        auto const& data = raw.get<CompoundTag>();
        for (auto const& [key, value] : data.mTags) {
            if (key != "sound_id" && key != "range") return ll::makeStringError("sound: unknown field " + key);
        }

        id = nbt::find(data, "sound_id");
        if (auto const* distance = nbt::find(data, "range")) {
            auto rawNumber = nbt::asNumber(*distance);
            auto value     = nbt::toFloat(*distance, "sound.range");
            if (!rawNumber || !std::isfinite(*rawNumber) || *rawNumber < 0.0 || !value) {
                return ll::makeStringError("sound.range: expected a finite non-negative number");
            }

            range = *value;
        }
    }

    if (!id || !id->is_string() || !Identifier::isValid(id->get<StringTag>())) {
        return ll::makeStringError("sound: expected a non-empty sound event ID");
    }

    return SoundEvent::fromString(id->get<StringTag>(), range);
}

CompoundTagVariant SoundEventNbt::write(SoundEvent const& sound) {
    if (!sound.mRange) return CompoundTagVariant{sound.toString()};

    CompoundTag result;
    result["sound_id"] = sound.toString();
    result["range"]    = FloatTag{*sound.mRange};

    return CompoundTagVariant{std::move(result)};
}

} // namespace companion
