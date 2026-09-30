#include "companion/component/structs/SoundEvent.h"

#include <mc/world/level/block/LevelSoundEventMap.h>

#include <unordered_map>

namespace companion {

SoundEvent::SoundEvent() { soundId = std::monostate{}; }

SoundEvent::SoundEvent(SharedTypes::Legacy::LevelSoundEvent event, std::optional<float> rangeVal) : range(rangeVal) {
    soundId = event;
}

SoundEvent::SoundEvent(std::string soundName, std::optional<float> rangeVal) : range(rangeVal) {
    soundId = std::move(soundName);
}

SoundEvent::SoundEvent(SoundEvent const& other) : range(other.range) { soundId = other.soundId; }

SoundEvent& SoundEvent::operator=(SoundEvent const& other) {
    if (this != &other) {
        soundId = other.soundId;
        range   = other.range;
    }

    return *this;
}

SoundEvent::SoundEvent(SoundEvent&& other) noexcept : range(other.range) { soundId = std::move(other.soundId); }

SoundEvent& SoundEvent::operator=(SoundEvent&& other) noexcept {
    if (this != &other) {
        soundId = std::move(other.soundId);
        range   = other.range;
    }

    return *this;
}

bool SoundEvent::empty() const { return std::holds_alternative<std::monostate>(soundId); }

std::string SoundEvent::toString() const {
    auto const& var = soundId;
    if (std::holds_alternative<SharedTypes::Legacy::LevelSoundEvent>(var)) {
        return LevelSoundEventMap::getName(std::get<SharedTypes::Legacy::LevelSoundEvent>(var));
    }
    if (std::holds_alternative<std::string>(var)) {
        return std::get<std::string>(var);
    }

    return "";
}

SoundEvent SoundEvent::fromString(std::string_view name, std::optional<float> rangeVal) {
    if (name.empty()) {
        return SoundEvent{};
    }

    std::string_view cleaned = name;
    if (cleaned.starts_with("minecraft:")) {
        cleaned.remove_prefix(10);
    }

    static const std::unordered_map<std::string_view, SharedTypes::Legacy::LevelSoundEvent> kJavaToBedrock{
        {"item.armor.equip_generic",    SharedTypes::Legacy::LevelSoundEvent::EquipGeneric  },
        {"item.armor.equip_leather",    SharedTypes::Legacy::LevelSoundEvent::EquipLeather  },
        {"item.armor.equip_chain",      SharedTypes::Legacy::LevelSoundEvent::EquipChain    },
        {"item.armor.equip_iron",       SharedTypes::Legacy::LevelSoundEvent::EquipIron     },
        {"item.armor.equip_gold",       SharedTypes::Legacy::LevelSoundEvent::EquipGold     },
        {"item.armor.equip_diamond",    SharedTypes::Legacy::LevelSoundEvent::EquipDiamond  },
        {"item.armor.equip_netherite",  SharedTypes::Legacy::LevelSoundEvent::EquipNetherite},
        {"item.armor.equip_elytra",     SharedTypes::Legacy::LevelSoundEvent::EquipElytra   },
        {"item.armor.equip_wolf",       SharedTypes::Legacy::LevelSoundEvent::EquipWolf     },
        {"entity.horse.saddle",         SharedTypes::Legacy::LevelSoundEvent::Saddle        },
        {"entity.horse.saddle_unequip", SharedTypes::Legacy::LevelSoundEvent::Unsaddle      },
        {"entity.sheep.shear",          SharedTypes::Legacy::LevelSoundEvent::Shear         },
        {"item.shears.snip",            SharedTypes::Legacy::LevelSoundEvent::Shear         },
    };

    if (auto it = kJavaToBedrock.find(cleaned); it != kJavaToBedrock.end()) {
        return SoundEvent{it->second, rangeVal};
    }

    auto const mapped = LevelSoundEventMap::getId(std::string(cleaned));
    if (mapped != SharedTypes::Legacy::LevelSoundEvent::Undefined) {
        return SoundEvent{mapped, rangeVal};
    }

    return SoundEvent{std::string(name), rangeVal};
}

} // namespace companion
