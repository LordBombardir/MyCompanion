#pragma once

#include "companion/component/behavior/Consumable/ConsumableUseState.h"

#include <mc/common/SubClientId.h>
#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/network/NetworkIdentifier.h>

#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

class Dimension;
class IClientInstance;
class ILevel;
class ItemStack;
class NetEventCallback;

namespace companion {

class ConsumableUseWelcomePacket;
class ConsumableUseStatePacket;

class ClientConsumableUseSession final {
public:
    static ClientConsumableUseSession& getInstance();

    void setEnabled(bool enabled);
    void beginConnection(NetworkIdentifier const& source, NetEventCallback& callback, IClientInstance& client);
    void endConnection(NetEventCallback& callback);
    void receive(NetworkIdentifier const& source, NetEventCallback& callback, ConsumableUseWelcomePacket const& packet);
    void receive(NetworkIdentifier const& source, NetEventCallback& callback, ConsumableUseStatePacket const& packet);

    [[nodiscard]] std::optional<ConsumableUseState>
    state(Player const& player, ItemStackBase const* rendered = nullptr);

private:
    struct Pose {
        WeakEntityRef                     mOwner;
        Dimension const*                  mDimension;
        std::shared_ptr<ItemStack const>  mItem;
        std::optional<ConsumableUseState> mState;
        std::uint64_t                     mTick;
        std::uint64_t                     mSequence;
    };

    struct Connection {
        NetworkIdentifier                       mServer;
        NetEventCallback*                       mCallback;
        IClientInstance*                        mClient;
        SubClientId                             mSubId;
        std::uint64_t                           mNonce;
        bool                                    mReady           = false;
        ILevel const*                           mLevel           = nullptr;
        std::uint64_t                           mRetiredSequence = 0;
        std::unordered_map<std::uint64_t, Pose> mPoses;
    };

    std::mutex              mMutex;
    bool                    mEnabled   = false;
    std::uint64_t           mNextNonce = 0;
    std::vector<Connection> mConnections;
};

} // namespace companion
