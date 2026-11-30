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

class InteractSwingRequestPacket;

class ServerInteractSwingSession final {
public:
    static ServerInteractSwingSession& getInstance();

    void               setEnabled(bool enabled);
    [[nodiscard]] bool isEnabled();

    [[nodiscard]] std::optional<std::uint64_t>
    acceptRequest(ServerPlayer const& player, InteractSwingRequestPacket const& request);

    [[nodiscard]] bool isIssued(ServerPlayer const& player, std::uint64_t sequence);
    [[nodiscard]] bool beginBroadcast(ServerPlayer const& player, std::uint64_t sequence);
    [[nodiscard]] bool isCurrentBroadcast(ServerPlayer const& player, std::uint64_t sequence);
    [[nodiscard]] bool isSupersededBroadcast(ServerPlayer const& player, std::uint64_t sequence);
    [[nodiscard]] std::optional<std::uint64_t> reserveDirect(ServerPlayer const& player);

private:
    struct RequestHistory {
        WeakEntityRef                         mOwner;
        NetworkIdentifierWithSubId            mConnection;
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
    // Caller holds mMutex; stale weak owners and connections are erased here.
    [[nodiscard]] RequestHistory* findRequestHistory(ServerPlayer const& player);

    std::mutex                                              mMutex;
    bool                                                    mEnabled      = false;
    std::uint64_t                                           mNextSequence = 0;
    std::unordered_map<ServerPlayer const*, RequestHistory> mRequestHistory;
    std::unordered_map<ServerPlayer const*, BroadcastOwner> mBroadcasts;
};

} // namespace companion
