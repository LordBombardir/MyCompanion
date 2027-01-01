#pragma once

#include "companion/network/sound/RangedSoundPackets.h"

#include <mc/deps/shared_types/legacy/LevelSoundEvent.h>

#include <mutex>

class ServerPlayer;
class Actor;
class Vec3;

namespace companion {

class ServerRangedSoundSession final {
public:
    static ServerRangedSoundSession& getInstance();
    void                             setEnabled(bool enabled);

    // False means no matching capability; callers can send a native fallback.
    bool        send(ServerPlayer& player, RangedSoundPacket& packet);
    static void play(Actor& owner, SharedTypes::Legacy::LevelSoundEvent event, Vec3 const& position, float range);
    static void playResource(Actor& owner, std::string_view name, Vec3 const& position, float range);

private:
    std::mutex    mMutex;
    bool          mEnabled      = false;
    std::uint64_t mNextSequence = 0;
};

} // namespace companion
