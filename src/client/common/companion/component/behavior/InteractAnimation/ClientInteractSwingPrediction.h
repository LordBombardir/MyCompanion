#pragma once

#include "companion/component/behavior/InteractAnimation/ClientInteractSwingSnapshot.h"
#include "companion/component/behavior/InteractAnimation/InteractSwingPackets.h"

#include <ll/api/base/Containers.h>

class IClientInstance;
class LocalPlayer;
class ILevel;

namespace companion {

// Engine-thread state. Network delivery may synchronously re-enter it, so no
// pending iterator/reference is retained across a native call or packet send.
class ClientInteractSwingPrediction final {
public:
    ClientInteractSwingPrediction(IClientInstance& client, ILevel const* level, std::uint64_t generation);

    [[nodiscard]] std::uint64_t begin(LocalPlayer& player, ActorSwingSource source, HandSlot hand);
    [[nodiscard]] bool          recordStart(LocalPlayer& player, std::uint64_t requestId);
    void                        complete(LocalPlayer& player, std::uint64_t requestId, bool accepted);
    void                        flush(LocalPlayer& player);
    void                        receive(InteractSwingResultPacket const& result);
    void                        receiveDirect(InteractSwingResultPacket const& result);
    void                        invalidate();

private:
    struct Checkpoint {
        ClientInteractSwingSnapshot mSnapshot;
        std::uint64_t               mTick;
        std::uint64_t               mRequestId;
    };

    struct Pending {
        InteractSwingRequestPacket                 mRequest;
        std::optional<ClientInteractSwingSnapshot> mBefore;
        std::optional<ClientInteractSwingSnapshot> mAfter;
        std::uint64_t                              mTick;
        bool                                       mReady = false;
        bool                                       mSent  = false;
    };

    [[nodiscard]] bool current(LocalPlayer const& player) const;
    void               project(LocalPlayer& player);

    IClientInstance&                       mClient;
    ILevel const*                          mLevel;
    std::uint64_t                          mGeneration;
    std::optional<WeakEntityRef>           mOwner;
    std::uint64_t                          mActorId          = 0;
    std::uint64_t                          mLastRequest      = 0;
    std::uint64_t                          mAcceptedSequence = 0;
    std::optional<Checkpoint>              mBaseline;
    std::uint64_t                          mBaselineAnchor = 0;
    ll::OrderedMap<std::uint64_t, Pending> mPending;
    bool                                   mSending = false;
};

} // namespace companion
