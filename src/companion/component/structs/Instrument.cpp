#include "companion/component/structs/Instrument.h"

#include "companion/component/util/Identifier.h"
#include "companion/component/util/NbtUtils.h"
#include "companion/component/util/SoundEventNbt.h"
#include "companion/component/util/TextFormatter.h"

#include <array>
#include <cmath>
#include <limits>

namespace companion {
namespace {

constexpr std::array<std::string_view, 8> kInstrumentNames{
    "ponder_goat_horn",
    "sing_goat_horn",
    "seek_goat_horn",
    "feel_goat_horn",
    "admire_goat_horn",
    "call_goat_horn",
    "yearn_goat_horn",
    "dream_goat_horn"
};

constexpr std::array kHornSounds{
    SharedTypes::Legacy::LevelSoundEvent::GoatCall0,
    SharedTypes::Legacy::LevelSoundEvent::GoatCall1,
    SharedTypes::Legacy::LevelSoundEvent::GoatCall2,
    SharedTypes::Legacy::LevelSoundEvent::GoatCall3,
    SharedTypes::Legacy::LevelSoundEvent::GoatCall4,
    SharedTypes::Legacy::LevelSoundEvent::GoatCall5,
    SharedTypes::Legacy::LevelSoundEvent::GoatCall6,
    SharedTypes::Legacy::LevelSoundEvent::GoatCall7
};

ll::Expected<Instrument> parseId(std::string_view id) {
    if (!Identifier::isValid(id)) return ll::makeStringError("instrument: invalid instrument ID");
    if (id.starts_with("minecraft:")) id.remove_prefix(10);

    for (std::size_t index = 0; index < kInstrumentNames.size(); ++index) {
        if (id != kInstrumentNames[index]) continue;

        Instrument result;
        result.mId            = "minecraft:" + std::string(id);
        result.mNativeVariant = static_cast<int>(index);
        result.mSound         = SoundEvent{kHornSounds[index]};

        CompoundTag description;
        // Bedrock's horn tooltip localizes this key using the native variant index.
        description["translate"] = "item.minecraft.goat_horn.sound." + std::to_string(index);
        result.mDescription      = std::move(description);
        return result;
    }

    return ll::makeStringError("instrument: unknown instrument ID; use a definition for a custom instrument");
}

} // namespace

int Instrument::durationTicks() const { return static_cast<int>(static_cast<double>(mUseDuration) * 20.0); }

CompoundTagVariant Instrument::toNbt() const {
    if (mId) return CompoundTagVariant{*mId};

    CompoundTag result;
    result["sound_event"]  = SoundEventNbt::write(mSound);
    result["use_duration"] = FloatTag{mUseDuration};
    result["range"]        = FloatTag{mRange};
    result["description"]  = mDescription;

    return CompoundTagVariant{std::move(result)};
}

ll::Expected<Instrument> Instrument::parse(CompoundTagVariant const& raw) {
    if (raw.is_string()) return parseId(raw.get<StringTag>());
    if (!raw.is_object()) return ll::makeStringError("instrument: expected an instrument ID or definition");

    auto const& data = raw.get<CompoundTag>();
    for (auto const& [key, value] : data.mTags) {
        if (key != "sound_event" && key != "use_duration" && key != "range" && key != "description") {
            return ll::makeStringError("instrument: unsupported field " + key);
        }
    }

    auto const* sound       = nbt::find(data, "sound_event");
    auto const* duration    = nbt::find(data, "use_duration");
    auto const* range       = nbt::find(data, "range");
    auto const* description = nbt::find(data, "description");
    if (!sound || !duration || !range || !description) {
        return ll::makeStringError("instrument: sound_event, use_duration, range and description are required");
    }

    Instrument result;

    auto parsedSound = SoundEventNbt::parse(*sound);
    if (!parsedSound) return ll::forwardError(parsedSound.error());

    // Inline instruments name resource sounds. Do not reinterpret a resource ID
    // as a level event merely because both registries contain the same spelling.
    auto const* soundId = sound->is_string() ? sound : nbt::find(sound->get<CompoundTag>(), "sound_id");
    result.mSound       = SoundEvent{soundId->get<StringTag>(), parsedSound->mRange};

    auto rawSeconds = nbt::asNumber(*duration);
    auto seconds    = nbt::toFloat(*duration, "instrument.use_duration");
    if (!rawSeconds || !std::isfinite(*rawSeconds) || *rawSeconds < 0.0 || !seconds || !std::isfinite(*seconds)
        || static_cast<double>(*seconds) * 20.0 > std::numeric_limits<int>::max()) {
        return ll::makeStringError(
            "instrument.use_duration: expected a finite non-negative duration within INT32_MAX ticks"
        );
    }

    result.mUseDuration = *seconds;

    auto rawRange = nbt::asNumber(*range);
    auto distance = nbt::toFloat(*range, "instrument.range");
    if (!rawRange || !std::isfinite(*rawRange) || *rawRange <= 0.0 || !distance || !std::isfinite(*distance)
        || *distance <= 0.0f) {
        return ll::makeStringError("instrument.range: expected a finite positive distance");
    }

    result.mRange = *distance;
    if (auto valid = TextFormatter::validate(*description, "instrument.description"); !valid) {
        return ll::forwardError(valid.error());
    }

    result.mDescription = *description;
    return result;
}

} // namespace companion
