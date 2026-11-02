#pragma once

#include "companion/component/behavior/InteractAnimation/InteractSwingOperation.h"
#include <cstdint>

class ServerPlayer;
class Level;

namespace companion {

class ServerInteractSwingAttempt final {
public:
    class RequestScope final {
    public:
        RequestScope(ServerPlayer& player, ActorSwingSource source, HandSlot hand);
        ~RequestScope();

        RequestScope(RequestScope const&)            = delete;
        RequestScope& operator=(RequestScope const&) = delete;

    private:
        friend class ServerInteractSwingAttempt;
        ServerPlayer&    mPlayer;
        ActorSwingSource mSource;
        HandSlot         mHand;
        bool             mConsumed = false;
        RequestScope*    mPrevious;
    };

    ServerInteractSwingAttempt(ServerPlayer& player, ActorSwingSource source, HandSlot hand);
    template <class Start>
    [[nodiscard]] static bool run(ServerPlayer& player, ActorSwingSource source, HandSlot hand, Start&& start) {
        ServerInteractSwingAttempt attempt(player, source, hand);
        bool const accepted = InteractSwingOperation::run(player, source, hand, std::forward<Start>(start));

        attempt.finish(accepted);
        return accepted;
    }

private:
    void                              finish(bool accepted);
    ServerPlayer&                     mPlayer;
    ActorSwingSource                  mSource;
    HandSlot                          mHand;
    std::optional<WeakEntityRef>      mOwner;
    Level const*                      mLevel = nullptr;
    std::optional<std::uint64_t>      mNonce;
    std::optional<std::uint64_t>      mSequence;
    std::uint64_t                     mActorId = 0;
    static thread_local RequestScope* mRequest;
};

} // namespace companion
