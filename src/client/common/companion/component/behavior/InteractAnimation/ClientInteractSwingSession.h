#pragma once

#include <ll/api/base/Containers.h>
#include <mc/common/SubClientId.h>
#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/network/NetworkIdentifier.h>

#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

class IClientInstance;
class NetEventCallback;
class Mob;
class ILevel;

namespace companion {

class InteractSwingResultPacket;
class ClientInteractSwingPrediction;

class ClientInteractSwingSession final {
public:
    static ClientInteractSwingSession& getInstance();

    void setEnabled(bool enabled);
    void beginConnection(NetworkIdentifier const& source, NetEventCallback& callback, IClientInstance& client);
    void endConnection(NetEventCallback& callback);
    void receive(NetworkIdentifier const& source, NetEventCallback& callback, InteractSwingResultPacket const& result);

    [[nodiscard]] std::optional<std::uint64_t>                   generation(IClientInstance const& client);
    [[nodiscard]] std::shared_ptr<ClientInteractSwingPrediction> prediction(IClientInstance const& client);
    [[nodiscard]] std::uint64_t reserveRequestId(IClientInstance const& client, std::uint64_t generation);
    void                        retire(IClientInstance const& client, std::uint64_t generation);
    [[nodiscard]] bool          acceptResult(
        IClientInstance const&           client,
        ILevel const&                    level,
        Mob&                             actor,
        std::uint64_t                    generation,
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
        std::uint64_t                                  mGeneration;
        ILevel const*                                  mLevel = nullptr;
        ll::DenseMap<std::uint64_t, Sequence>          mSequences;
        std::shared_ptr<ClientInteractSwingPrediction> mPrediction;
    };

    std::mutex              mMutex;
    bool                    mEnabled        = false;
    std::uint64_t           mNextGeneration = 0;
    std::uint64_t           mNextRequest    = 0;
    std::vector<Connection> mConnections;
};

} // namespace companion
