#include "companion/component/structs/SoundEvent.h"

#include <mc/world/level/block/LevelSoundEventMap.h>

#include <unordered_map>

namespace companion {

SoundEvent::SoundEvent() { mSoundId = std::monostate{}; }

SoundEvent::SoundEvent(SharedTypes::Legacy::LevelSoundEvent event, std::optional<float> range) : mRange(range) {
    mSoundId = event;
}

SoundEvent::SoundEvent(std::string soundName, std::optional<float> range) : mRange(range) {
    mSoundId = std::move(soundName);
}

SoundEvent::SoundEvent(SoundEvent const& other) : mRange(other.mRange) { mSoundId = other.mSoundId; }

SoundEvent& SoundEvent::operator=(SoundEvent const& other) {
    if (this != &other) {
        mSoundId = other.mSoundId;
        mRange   = other.mRange;
    }

    return *this;
}

SoundEvent::SoundEvent(SoundEvent&& other) noexcept : mRange(other.mRange) { mSoundId = std::move(other.mSoundId); }

SoundEvent& SoundEvent::operator=(SoundEvent&& other) noexcept {
    if (this != &other) {
        mSoundId = std::move(other.mSoundId);
        mRange   = other.mRange;
    }

    return *this;
}

bool SoundEvent::empty() const { return std::holds_alternative<std::monostate>(mSoundId); }

std::string SoundEvent::toString() const {
    auto const& var = mSoundId;
    if (std::holds_alternative<SharedTypes::Legacy::LevelSoundEvent>(var)) {
        return LevelSoundEventMap::getName(std::get<SharedTypes::Legacy::LevelSoundEvent>(var));
    }
    if (std::holds_alternative<std::string>(var)) {
        return std::get<std::string>(var);
    }

    return "";
}

SoundEvent SoundEvent::fromString(std::string_view name, std::optional<float> range) {
    if (name.empty()) {
        return SoundEvent{};
    }

    std::string_view cleaned = name;
    if (cleaned.starts_with("minecraft:")) {
        cleaned.remove_prefix(10);
    }

    static const std::unordered_map<std::string_view, SharedTypes::Legacy::LevelSoundEvent> kJavaToBedrock{
        {"entity.generic.eat",          SharedTypes::Legacy::LevelSoundEvent::Eat           },
        {"entity.generic.drink",        SharedTypes::Legacy::LevelSoundEvent::Drink         },
        {"entity.generic.burp",         SharedTypes::Legacy::LevelSoundEvent::Burp          },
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
        return SoundEvent{it->second, range};
    }

    auto const mapped = LevelSoundEventMap::getId(std::string(cleaned));
    if (mapped != SharedTypes::Legacy::LevelSoundEvent::Undefined) {
        return SoundEvent{mapped, range};
    }

    return SoundEvent{std::string(name), range};
}

} // namespace companion
