#pragma once

#include <ll/api/Expected.h>
#include <mc/common/SubClientId.h>
#include <mc/network/NetworkIdentifier.h>

#include <cstdint>
#include <mutex>
#include <vector>

class IClientInstance;
class ILevel;
class NetEventCallback;

namespace companion {

class RangedSoundPacket;

ll::Expected<> enableClientRangedSoundNetwork();
void           disableClientRangedSoundNetwork();

class ClientRangedSoundSession final {
public:
    static ClientRangedSoundSession& getInstance();

    void setEnabled(bool enabled);

    void beginConnection(NetworkIdentifier const& source, NetEventCallback& callback, IClientInstance& client);
    void endConnection(NetEventCallback& callback);
    void receive(NetworkIdentifier const& source, NetEventCallback& callback, RangedSoundPacket const& packet);

private:
    struct Connection {
        NetworkIdentifier mServer;
        NetEventCallback* mCallback;
        IClientInstance*  mClient;
        ILevel const*     mLevel;
        SubClientId       mSubId;
        std::uint64_t     mGeneration;
        std::uint64_t     mSequence = 0;
    };

    std::mutex              mMutex;
    bool                    mEnabled        = false;
    std::uint64_t           mNextGeneration = 0;
    std::vector<Connection> mConnections;
};

} // namespace companion
