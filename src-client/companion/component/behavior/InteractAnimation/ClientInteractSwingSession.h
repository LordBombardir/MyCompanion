#pragma once

#include <mc/common/SubClientId.h>
#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/network/NetworkIdentifier.h>

#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <vector>

class IClientInstance;
class NetEventCallback;
class Mob;
class ILevel;

namespace companion {

class InteractSwingWelcomePacket;
class InteractSwingResultPacket;
class ClientInteractSwingPrediction;

class ClientInteractSwingSession final {
public:
    static ClientInteractSwingSession& getInstance();

    void setEnabled(bool enabled);
    void beginConnection(NetworkIdentifier const& source, NetEventCallback& callback, IClientInstance& client);
    void endConnection(NetEventCallback& callback);
    void
    receive(NetworkIdentifier const& source, NetEventCallback& callback, InteractSwingWelcomePacket const& welcome);
    void receive(NetworkIdentifier const& source, NetEventCallback& callback, InteractSwingResultPacket const& result);

    [[nodiscard]] std::optional<std::uint64_t>                   nonce(IClientInstance const& client);
    [[nodiscard]] std::shared_ptr<ClientInteractSwingPrediction> prediction(IClientInstance const& client);
    void               retire(IClientInstance const& client, std::uint64_t nonce);
    [[nodiscard]] bool acceptResult(
        IClientInstance const&           client,
        ILevel const&                    level,
        Mob&                             actor,
        InteractSwingResultPacket const& result
    );

private:
    struct Sequence {
        WeakEntityRef mOwner;
        std::uint64_t mValue;
    };

    struct Connection {
        NetworkIdentifier                              mServer;
        NetEventCallback*                              mCallback;
        IClientInstance*                               mClient;
        SubClientId                                    mSubId;
        std::uint64_t                                  mNonce;
        bool                                           mReady = false;
        ILevel const*                                  mLevel = nullptr;
        std::unordered_map<std::uint64_t, Sequence>    mSequences;
        std::shared_ptr<ClientInteractSwingPrediction> mPrediction;
    };

    std::mutex              mMutex;
    bool                    mEnabled   = false;
    std::uint64_t           mNextNonce = 0;
    std::vector<Connection> mConnections;
};

} // namespace companion
