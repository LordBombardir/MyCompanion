#include "companion/component/structs/SoundEvent.h"

#include <ll/api/base/Containers.h>
#include <mc/util/BidirectionalUnorderedMap.h>
#include <mc/world/level/block/LevelSoundEventMap.h>

#include <algorithm>
#include <cctype>

namespace companion {

using SoundEventNativeId = SharedTypes::Legacy::LevelSoundEvent;
using SoundEventNameMap  = BidirectionalUnorderedMap<std::string, SoundEventNativeId>;

static SoundEventNameMap const* soundNames() { return &LevelSoundEventMap::map(); }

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
    if (auto const* event = std::get_if<SoundEventNativeId>(&var)) {
        if (auto const* names = soundNames()) {
            auto const it = names->mLeft.find(*event);
            if (it != names->mLeft.end()) return it->second;
        }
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

    static ll::SmallDenseMap<std::string_view, SharedTypes::Legacy::LevelSoundEvent> const JavaToBedrock{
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

    if (auto it = JavaToBedrock.find(cleaned); it != JavaToBedrock.end()) {
        return SoundEvent{it->second, range};
    }

    if (auto const* names = soundNames()) {
        std::string lower(cleaned);
        std::ranges::transform(lower, lower.begin(), [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        });
        auto const it = names->mRight.find(lower);
        if (it != names->mRight.end() && it->second != SoundEventNativeId::Undefined) {
            return SoundEvent{it->second, range};
        }
    }

    return SoundEvent{std::string(name), range};
}

} // namespace companion
