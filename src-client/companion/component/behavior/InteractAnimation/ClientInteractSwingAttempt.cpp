#include "companion/component/behavior/InteractAnimation/ClientInteractSwingAttempt.h"

#include "companion/component/behavior/InteractAnimation/ClientInteractSwingPrediction.h"
#include "companion/component/behavior/InteractAnimation/ClientInteractSwingSession.h"

#include <mc/client/game/IClientInstance.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/network/PacketSender.h>
#include <mc/network/packet/AnimatePacket.h>

namespace companion {

thread_local ClientInteractSwingAttempt* ClientInteractSwingAttempt::mCurrent = nullptr;

ClientInteractSwingAttempt::ClientInteractSwingAttempt(LocalPlayer& player, ActorSwingSource source, HandSlot hand)
: mPlayer(player),
  mSource(source),
  mSender(&static_cast<PacketSender&>(player.mPacketSender)),
  mPrevious(mCurrent) {
    IClientInstance& client = player.mClient;
    mPrediction             = ClientInteractSwingSession::getInstance().prediction(client);
    // Establish the nearest scope even for unrelated/native swings. Nested
    // sends must never search past it and inherit an older interaction ticket.
    mCurrent = this;
    try {
        if (mPrediction) mRequestId = mPrediction->begin(player, source, hand);
    } catch (...) {
        mCurrent = mPrevious;
        if (mPrediction) {
            mPrediction->invalidate();
        }

        throw;
    }
}

ClientInteractSwingAttempt::~ClientInteractSwingAttempt() {
    if (mFinished) return;

    mCurrent = mPrevious;
    if (mPrediction && mRequestId) mPrediction->invalidate();
}

void ClientInteractSwingAttempt::finish(bool accepted) {
    mCurrent  = mPrevious;
    mFinished = true;
    if (!mPrediction) return;

    if (mRequestId) {
        mPrediction->complete(mPlayer, mRequestId, accepted);
        mPrediction->flush(mPlayer);
    } else if (accepted) {
        mPrediction->invalidate();
    }
}

bool ClientInteractSwingAttempt::intercept(PacketSender& sender, Packet const& packet) {
    auto* attempt = mCurrent;
    if (!attempt || attempt->mSender != &sender || !attempt->mRequestId
        || packet.getId() != MinecraftPacketIds::Animate) {
        return false;
    }

    auto const&           animate = static_cast<AnimatePacket const&>(packet);
    ActorRuntimeID const& actorId = animate.mRuntimeId;

    std::optional<ActorSwingSource> const& source = animate.mSwingSource;
    if (animate.mAction != AnimatePacketPayload::Action::Swing || actorId != attempt->mPlayer.getRuntimeID() || !source
        || *source != attempt->mSource) {
        return false;
    }

    if (attempt->mPrediction->recordStart(attempt->mPlayer, attempt->mRequestId)) return true;

    attempt->mPrediction->invalidate();
    return false;
}

} // namespace companion
