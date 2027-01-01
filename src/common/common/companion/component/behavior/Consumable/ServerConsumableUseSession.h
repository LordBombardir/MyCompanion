#pragma once

#include "companion/component/behavior/Consumable/ConsumableUsePackets.h"

#include <ll/api/base/Containers.h>
#include <mc/deps/ecs/WeakEntityRef.h>

#include <mutex>

class Level;
class ServerPlayer;

namespace companion {

class ServerConsumableUseSession final {
public:
    static ServerConsumableUseSession& getInstance();

    void                                                  setEnabled(bool enabled);
    [[nodiscard]] std::optional<ConsumableUseStatePacket> snapshot(ServerPlayer& player, bool force);
    [[nodiscard]] bool                                    isCurrent(ServerPlayer const& player, std::uint64_t sequence);

private:
    struct Publisher {
        WeakEntityRef                     mOwner;
        Level const*                      mLevel;
        std::uint64_t                     mActorId;
        std::uint64_t                     mIssued;
        std::optional<std::uint64_t>      mLastTick;
        std::optional<ConsumableUseState> mLastState;
    };

    [[nodiscard]] Publisher* findPublisher(ServerPlayer const& player);

    std::mutex                                   mMutex;
    bool                                         mEnabled      = false;
    std::uint64_t                                mNextSequence = 0;
    ll::DenseMap<ServerPlayer const*, Publisher> mPublishers;
};

} // namespace companion
