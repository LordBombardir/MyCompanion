#include "companion/component/behavior/Consumable/ConsumableSoundBehavior.h"
#include "companion/network/sound/ServerRangedSoundSession.h"

#include <mc/deps/core/math/Vec3.h>
#include <mc/network/packet/PlaySoundPacket.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/ActorSoundIdentifier.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/dimension/Dimension.h>

#include <cmath>
#include <limits>

namespace companion {

void ConsumableSoundBehavior::play(Actor& actor, SoundEvent const& sound, Vec3 const& position) {
    if (actor.isClientSide() || actor.mRemoved || sound.empty()) return;
    if (sound.mRange) {
        if (auto const* native = std::get_if<SharedTypes::Legacy::LevelSoundEvent>(&sound.mSoundId)) {
            ServerRangedSoundSession::play(actor, *native, position, *sound.mRange);
        } else if (auto const* name = std::get_if<std::string>(&sound.mSoundId)) {
            ServerRangedSoundSession::playResource(actor, *name, position, *sound.mRange);
        }

        return;
    }
    if (auto const* native = std::get_if<SharedTypes::Legacy::LevelSoundEvent>(&sound.mSoundId)) {
        actor.getLevel().broadcastSoundEvent(
            actor.getDimensionBlockSource(),
            *native,
            position,
            -1,
            ActorSoundIdentifier{actor},
            false,
            std::nullopt
        );
    } else if (auto const* name = std::get_if<std::string>(&sound.mSoundId)) {
        // PlaySoundPacket uses eighths of a block, truncated towards zero (native /playsound).
        // Validate before converting to int; a malformed actor position must not cause undefined conversion.
        auto encode = [](float coordinate) -> std::optional<int> {
            double const scaled = static_cast<double>(coordinate) * 8.0;
            if (!std::isfinite(scaled) || scaled < std::numeric_limits<int>::min()
                || scaled > std::numeric_limits<int>::max()) {
                return std::nullopt;
            }
            return static_cast<int>(scaled);
        };

        auto const x = encode(position.x);
        auto const y = encode(position.y);
        auto const z = encode(position.z);
        if (!x || !y || !z) return;

        PlaySoundPacket packet{};
        packet.mName                     = *name;
        packet.mPos                      = BlockPos{*x, *y, *z};
        packet.mVolume                   = 1.0f;
        packet.mPitch                    = 1.0f;
        packet.mLoopCount                = 0;
        packet.mBypassListenerRangeCheck = false;
        packet.mSerializationMode        = SerializationMode::ManualOnly;

        actor.getDimension().sendPacketForEntity(actor, packet, nullptr);
    }
}

} // namespace companion
