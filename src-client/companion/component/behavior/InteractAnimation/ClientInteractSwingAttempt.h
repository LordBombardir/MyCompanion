#pragma once

#include "companion/component/behavior/InteractAnimation/InteractSwingOperation.h"

#include <cstdint>
#include <memory>

class LocalPlayer;
class Packet;
class PacketSender;

namespace companion {

class ClientInteractSwingPrediction;

class ClientInteractSwingAttempt final {
public:
    ClientInteractSwingAttempt(LocalPlayer& player, ActorSwingSource source, HandSlot hand);
    ~ClientInteractSwingAttempt();

    ClientInteractSwingAttempt(ClientInteractSwingAttempt const&)            = delete;
    ClientInteractSwingAttempt& operator=(ClientInteractSwingAttempt const&) = delete;

    template <class Start>
    [[nodiscard]] static bool run(LocalPlayer& player, ActorSwingSource source, HandSlot hand, Start&& start) {
        ClientInteractSwingAttempt attempt(player, source, hand);
        bool const accepted = InteractSwingOperation::run(player, source, hand, std::forward<Start>(start));

        attempt.finish(accepted);
        return accepted;
    }

    [[nodiscard]] static bool intercept(PacketSender& sender, Packet const& packet);

private:
    void finish(bool accepted);

    LocalPlayer&                                    mPlayer;
    ActorSwingSource                                mSource;
    PacketSender*                                   mSender;
    std::shared_ptr<ClientInteractSwingPrediction>  mPrediction;
    std::uint64_t                                   mRequestId = 0;
    bool                                            mFinished  = false;
    ClientInteractSwingAttempt*                     mPrevious;
    static thread_local ClientInteractSwingAttempt* mCurrent;
};

} // namespace companion
