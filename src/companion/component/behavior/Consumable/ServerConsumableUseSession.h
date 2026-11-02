#pragma once

#include "companion/component/behavior/Consumable/ConsumableUsePackets.h"

#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/network/NetworkIdentifierWithSubId.h>

#include <chrono>
#include <mutex>
#include <unordered_map>

class Level;
class ServerPlayer;

namespace companion {

class ServerConsumableUseSession final {
public:
    static ServerConsumableUseSession& getInstance();

    void setEnabled(bool enabled);
    [[nodiscard]] std::optional<ConsumableUseWelcomePacket>
                                               accept(ServerPlayer& player, ConsumableUseHelloPacket const& hello);
    [[nodiscard]] std::optional<std::uint64_t> nonce(ServerPlayer const& player);

    // Internal snapshots have no recipient nonce until the broadcaster selects
    // an authenticated observer. They are never sent directly as wire packets.
    [[nodiscard]] std::optional<ConsumableUseStatePacket> snapshot(ServerPlayer& player, bool force);
    [[nodiscard]] bool                                    isCurrent(ServerPlayer const& player, std::uint64_t sequence);

private:
    struct Peer {
        WeakEntityRef                         mOwner;
        NetworkIdentifierWithSubId            mConnection;
        std::uint64_t                         mNonce;
        std::chrono::steady_clock::time_point mWindow;
        unsigned                              mOffers;
    };

    struct Publisher {
        WeakEntityRef                     mOwner;
        Level const*                      mLevel;
        std::uint64_t                     mActorId;
        std::uint64_t                     mIssued;
        std::optional<std::uint64_t>      mLastTick;
        std::optional<ConsumableUseState> mLastState;
    };

    [[nodiscard]] Peer*      findPeer(ServerPlayer const& player);
    [[nodiscard]] Publisher* findPublisher(ServerPlayer const& player);

    std::mutex                                         mMutex;
    bool                                               mEnabled      = false;
    std::uint64_t                                      mNextSequence = 0;
    std::unordered_map<ServerPlayer const*, Peer>      mPeers;
    std::unordered_map<ServerPlayer const*, Publisher> mPublishers;
};

} // namespace companion
