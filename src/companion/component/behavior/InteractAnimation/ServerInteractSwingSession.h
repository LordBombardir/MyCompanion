#pragma once

#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/network/NetworkIdentifierWithSubId.h>

#include <chrono>
#include <cstdint>
#include <mutex>
#include <optional>
#include <unordered_map>

class ServerPlayer;
class Level;

namespace companion {

class InteractSwingHelloPacket;
class InteractSwingWelcomePacket;
class InteractSwingRequestPacket;

class ServerInteractSwingSession final {
public:
    static ServerInteractSwingSession& getInstance();

    void               setEnabled(bool enabled);
    [[nodiscard]] bool isEnabled();

    // The packet entry point authenticates the connection before resolving its
    // ServerPlayer; a network-supplied actor ID is never used here.
    [[nodiscard]] std::optional<InteractSwingWelcomePacket>
    accept(ServerPlayer& player, InteractSwingHelloPacket const& hello);

    [[nodiscard]] std::optional<std::uint64_t> nonce(ServerPlayer const& player);

    [[nodiscard]] std::optional<std::uint64_t>
    acceptRequest(ServerPlayer const& player, InteractSwingRequestPacket const& request);

    [[nodiscard]] bool beginBroadcast(ServerPlayer const& player, std::uint64_t nonce, std::uint64_t sequence);
    [[nodiscard]] bool isCurrentBroadcast(ServerPlayer const& player, std::uint64_t nonce, std::uint64_t sequence);
    [[nodiscard]] bool isSupersededBroadcast(ServerPlayer const& player, std::uint64_t nonce, std::uint64_t sequence);
    [[nodiscard]] std::optional<std::uint64_t> reserveDirect(ServerPlayer const& player);
    [[nodiscard]] bool                         beginDirectBroadcast(ServerPlayer const& player, std::uint64_t sequence);
    [[nodiscard]] bool isCurrentDirectBroadcast(ServerPlayer const& player, std::uint64_t sequence);

private:
    struct Peer {
        WeakEntityRef                         mOwner;
        NetworkIdentifierWithSubId            mConnection;
        std::uint64_t                         mNonce;
        std::chrono::steady_clock::time_point mWindow;
        unsigned                              mOffers;
        std::uint64_t                         mLastRequest = 0;
        std::chrono::steady_clock::time_point mRequestWindow{};
        unsigned                              mRequests = 0;
    };

    struct BroadcastOwner {
        WeakEntityRef              mOwner;
        NetworkIdentifierWithSubId mConnection;
        Level const*               mLevel;
        std::uint64_t              mActorId;
        std::uint64_t              mFirst;
        std::uint64_t              mIssued;
        std::uint64_t              mLast = 0;
    };
    [[nodiscard]] std::uint64_t   issue(ServerPlayer const& player);
    [[nodiscard]] BroadcastOwner* findBroadcastOwner(ServerPlayer const& player);
    [[nodiscard]] bool            claimBroadcast(ServerPlayer const& player, std::uint64_t sequence);

    // Caller holds mMutex; stale weak owners and connections are erased here.
    [[nodiscard]] Peer* findPeer(ServerPlayer const& player);

    std::mutex                                              mMutex;
    bool                                                    mEnabled      = false;
    std::uint64_t                                           mNextSequence = 0;
    std::unordered_map<ServerPlayer const*, Peer>           mPeers;
    std::unordered_map<ServerPlayer const*, BroadcastOwner> mBroadcasts;
};

} // namespace companion
