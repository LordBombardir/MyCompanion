#include "companion/component/behavior/Instrument/InstrumentSoundBehavior.h"

#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/network/packet/PlaySoundPacket.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/dimension/Dimension.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace companion {

std::optional<std::string> InstrumentSoundBehavior::resourceName(Instrument const& instrument) {
    if (instrument.mNativeVariant) {
        int const index = *instrument.mNativeVariant;
        // vanilla_1.20.40/sounds.json maps horn_call0..7 to horn.call.0..7 at volume 16.
        if (index >= 0 && index < 8) return "horn.call." + std::to_string(index);
        return std::nullopt;
    }

    auto const* id = std::get_if<std::string>(&instrument.mSound.mSoundId);
    if (!id || id->empty()) return std::nullopt;

    std::string_view name = *id;
    if (name.starts_with("minecraft:")) name.remove_prefix(10);

    constexpr std::string_view kJavaHorn = "item.goat_horn.sound.";
    if (name.starts_with(kJavaHorn) && name.size() == kJavaHorn.size() + 1 && name.back() >= '0' && name.back() <= '7')
        return "horn.call." + std::string(1, name.back());
    if (name == "entity.creeper.primed") return "random.fuse";
    if (name == "entity.generic.eat") return "random.eat";
    if (name == "entity.generic.drink") return "random.drink";
    if (name == "entity.generic.burp") return "random.burp";
    return std::string(name);
}

void InstrumentSoundBehavior::play(Player& owner, Instrument const& instrument, Vec3 const& position) {
    if (owner.isClientSide() || owner.mRemoved) return;

    auto const  name  = resourceName(instrument);
    float const range = instrument.mSound.mRange.value_or(instrument.mRange);
    if (!name || !std::isfinite(range) || range <= 0.0f) return;

    auto encode = [](float coordinate) -> std::optional<int> {
        double const value = static_cast<double>(coordinate) * 8.0;
        if (!std::isfinite(value) || value < std::numeric_limits<int>::min()
            || value > std::numeric_limits<int>::max()) {
            return std::nullopt;
        }
        return static_cast<int>(value);
    };

    Vec3 const sourcePosition(position);
    auto const x = encode(sourcePosition.x), y = encode(sourcePosition.y), z = encode(sourcePosition.z);
    if (!x || !y || !z) return;

    PlaySoundPacket packet{};
    packet.mName                     = *name;
    packet.mPos                      = BlockPos{*x, *y, *z};
    packet.mVolume                   = std::max(range / 16.0f, std::numeric_limits<float>::min());
    packet.mPitch                    = 1.0f;
    packet.mLoopCount                = 0;
    packet.mBypassListenerRangeCheck = true;
    packet.mSerializationMode        = SerializationMode::ManualOnly;

    auto const  ownerRef    = owner.getEntityContext().getWeakRef();
    auto const* level       = &owner.getLevel();
    auto const  dimensionId = owner.getDimensionId();

    std::vector<WeakEntityRef> recipients;
    owner.getDimension().forEachPlayer([&](Player& player) {
        recipients.push_back(player.getEntityContext().getWeakRef());
        return true;
    });

    double const rangeSquared = static_cast<double>(range) * range;
    for (auto const& recipient : recipients) {
        auto const liveOwner = ownerRef.tryUnwrap();
        if (!liveOwner || &*liveOwner != &owner || owner.mRemoved || &owner.getLevel() != level
            || owner.getDimensionId() != dimensionId) {
            break;
        }

        auto const live = recipient.tryUnwrap();
        if (!live || live->mRemoved || !live->isPlayer() || live->isClientSide() || &live->getLevel() != level
            || live->getDimensionId() != dimensionId) {
            continue;
        }

        auto const& listener = live->getPosition();

        double const dx = static_cast<double>(listener.x) - sourcePosition.x;
        double const dy = static_cast<double>(listener.y) - sourcePosition.y;
        double const dz = static_cast<double>(listener.z) - sourcePosition.z;

        double const distanceSquared = dx * dx + dy * dy + dz * dz;
        if (!std::isfinite(distanceSquared) || distanceSquared > rangeSquared) continue;

        packet.sendTo(static_cast<Player&>(*live));
    }
}

} // namespace companion
