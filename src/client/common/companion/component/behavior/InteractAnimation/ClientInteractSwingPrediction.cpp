#include "companion/component/behavior/InteractAnimation/ClientInteractSwingPrediction.h"

#include "companion/component/behavior/InteractAnimation/ClientInteractSwingSession.h"

#include <mc/client/game/IClientInstance.h>
#include <mc/client/multiplayer/ClientLevel.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/legacy/ActorRuntimeID.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/Tick.h>

#include <algorithm>
#include <utility>

namespace companion {

ClientInteractSwingPrediction::ClientInteractSwingPrediction(
    IClientInstance& client,
    ILevel const*    level,
    std::uint64_t    generation
)
: mClient(client),
  mLevel(level),
  mGeneration(generation) {}

bool ClientInteractSwingPrediction::current(LocalPlayer const& player) const {
    if (ClientInteractSwingSession::getInstance().generation(mClient) != mGeneration || !mLevel
        || mClient.getLevel() != mLevel || mClient.getLocalPlayer() != &player || player.mRemoved
        || !player.isClientSide() || &player.getLevel() != mLevel) {
        return false;
    }

    if (!mOwner) return true;

    auto owner = mOwner->tryUnwrap();
    return owner && &*owner == &player && static_cast<std::uint64_t>(player.getRuntimeID()) == mActorId;
}

void ClientInteractSwingPrediction::invalidate() {
    mPending.clear();
    mBaseline.reset();
    mBaselineAnchor = 0;
    mOwner.reset();
    mActorId = 0;
}

std::uint64_t ClientInteractSwingPrediction::begin(LocalPlayer& player, ActorSwingSource source, HandSlot hand) {
    if (!InteractSwingRequestPacket::canSendToServer()) return 0;
    if (!current(player)) {
        invalidate();
        if (!current(player)) return 0;
    }

    std::uint64_t const tick = player.getLevel().getCurrentTick().tickID;
    // Bound unanswered predictions, including a connection whose server stopped
    // responding. Old tickets remain unusable after retiring this local batch.
    if (mPending.size() >= 256
        || (!mPending.empty()
            && (tick < mPending.begin()->second.mTick || tick - mPending.begin()->second.mTick > 200))) {
        invalidate();
    }

    if (!mOwner) {
        mOwner   = player.getEntityContext().getWeakRef();
        mActorId = player.getRuntimeID();
    }

    if (mActorId == 0) return 0;

    InteractSwingRequestPacket request;
    request.mSource      = source;
    request.mHand        = hand;
    request.mActorId     = mActorId;
    request.mSenderSubId = mClient.getClientSubId();
    request.mRequestId   = ClientInteractSwingSession::getInstance().reserveRequestId(mClient, mGeneration);
    if (!request.isValid()) return 0;

    // Snapshot capture calls native Item methods. Reserve both the ID and an
    // unsendable ordering barrier before those methods can re-enter begin().
    mLastRequest = request.mRequestId;
    mPending.emplace(request.mRequestId, Pending{request, std::nullopt, std::nullopt, tick});

    auto before = ClientInteractSwingSnapshot::capture(player);
    if (!before || !current(player)) {
        mPending.erase(request.mRequestId);
        return 0;
    }

    auto found = mPending.find(request.mRequestId);
    if (found == mPending.end()) return 0;

    found->second.mBefore = *before;
    if (!mBaseline || (mBaseline->mRequestId == 0 && request.mRequestId < mBaselineAnchor)) {
        mBaseline.emplace(Checkpoint{*before, tick, 0});
        mBaselineAnchor = request.mRequestId;
    }

    return request.mRequestId;
}

bool ClientInteractSwingPrediction::recordStart(LocalPlayer& player, std::uint64_t requestId) {
    if (!current(player) || !mPending.contains(requestId)) return false;
    auto const& pending = mPending.at(requestId);
    if (pending.mAfter) return true;
    if (player.mSwingingHand.get() != pending.mRequest.mHand || player.mSwingTime != -1) return false;

    auto after = ClientInteractSwingSnapshot::capture(player);
    if (!after || !current(player)) return false;

    auto found = mPending.find(requestId);
    if (found == mPending.end()) return false;

    if (!found->second.mAfter) found->second.mAfter = std::move(after);
    return true;
}

void ClientInteractSwingPrediction::complete(LocalPlayer& player, std::uint64_t requestId, bool accepted) {
    if (!current(player)) {
        invalidate();
        return;
    }

    auto found = mPending.find(requestId);
    if (found == mPending.end() || !found->second.mBefore) return;

    // A successful native start without an intercepted packet already went
    // through vanilla. Never send a second request for that same operation.
    if (accepted && !found->second.mAfter) {
        invalidate();
        return;
    }

    if (!accepted) found->second.mAfter.reset();
    found->second.mReady = true;
}

void ClientInteractSwingPrediction::flush(LocalPlayer& player) {
    if (mSending) return;

    mSending = true;
    struct SendingGuard {
        bool& mFlag;
        ~SendingGuard() { mFlag = false; }
    } guard{mSending};

    while (current(player)) {
        auto found =
            std::find_if(mPending.begin(), mPending.end(), [](auto const& entry) { return !entry.second.mSent; });
        if (found == mPending.end() || !found->second.mReady) return;
        if (!InteractSwingRequestPacket::canSendToServer()) {
            invalidate();
            ClientInteractSwingSession::getInstance().retire(mClient, mGeneration);
            return;
        }

        auto const request  = found->second.mRequest;
        found->second.mSent = true;
        // Publish completion before sending: local-server delivery can return
        // an acknowledgement, remove this ticket, and start a newer swing.
        try {
            request.sendToServer();
        } catch (...) {
            invalidate();

            ClientInteractSwingSession::getInstance().retire(mClient, mGeneration);
            return;
        }
    }

    invalidate();
}

void ClientInteractSwingPrediction::project(LocalPlayer& player) {
    if (!current(player) || !mBaseline) return;

    auto checkpoint = *mBaseline;
    for (auto it = mPending.rbegin(); it != mPending.rend(); ++it) {
        if (it->first <= checkpoint.mRequestId) break;
        if (it->second.mAfter) {
            checkpoint = Checkpoint{*it->second.mAfter, it->second.mTick, it->first};
            break;
        }
    }

    std::uint64_t const tick = player.getLevel().getCurrentTick().tickID;
    if (tick < checkpoint.mTick || !current(player)) {
        invalidate();
        return;
    }

    if (!checkpoint.mSnapshot.restore(player, tick - checkpoint.mTick)) {
        invalidate();
    }
}

void ClientInteractSwingPrediction::receive(InteractSwingResultPacket const& result) {
    auto* player = mClient.getLocalPlayer();
    if (!player || !current(*player) || !result.isValid() || result.mSenderSubId != SubClientId::Server
        || result.mActorId != mActorId) {
        return;
    }

    auto found = mPending.find(result.mRequestId);
    if (found == mPending.end() || !found->second.mBefore || !found->second.mReady || !found->second.mSent
        || result.mSource != found->second.mRequest.mSource
        || (!result.mState && result.mHand != found->second.mRequest.mHand)) {
        return;
    }
    if (result.mAccepted && result.mSequence > mAcceptedSequence) {
        auto confirmed = found->second.mAfter ? found->second.mAfter->confirmed(result.mState)
                                              : found->second.mBefore->started(result.mHand, result.mState);
        if (!confirmed) return;

        mAcceptedSequence = result.mSequence;
        mBaseline.emplace(Checkpoint{*confirmed, found->second.mTick, found->first});
    }

    // A refusal retires only its own prediction. It never raises the accepted
    // sequence barrier, so an earlier still-pending acceptance can arrive later.
    mPending.erase(found);
    project(*player);
}

void ClientInteractSwingPrediction::receiveDirect(InteractSwingResultPacket const& result) {
    auto* player = mClient.getLocalPlayer();
    if (!player || !result.isValid() || !result.mAccepted || result.mRequestId != 0
        || result.mSenderSubId != SubClientId::Server
        || static_cast<std::uint64_t>(player->getRuntimeID()) != result.mActorId
        || result.mSequence <= mAcceptedSequence)
        return;

    if (!current(*player)) {
        invalidate();
        if (!current(*player)) return;
    }

    // Capture the ordering boundary before native getters can re-enter. A newer
    // local prediction created during capture must still win visual priority.
    auto const          boundary = mLastRequest;
    std::uint64_t const tick     = player->getLevel().getCurrentTick().tickID;

    auto before = ClientInteractSwingSnapshot::capture(*player);
    if (!before || !current(*player) || result.mSequence <= mAcceptedSequence) return;

    auto started = before->started(result.mHand, result.mState);
    if (!started) return;

    if (!mOwner) {
        mOwner   = player->getEntityContext().getWeakRef();
        mActorId = result.mActorId;
    }

    mAcceptedSequence = result.mSequence;
    mBaseline.emplace(Checkpoint{*started, tick, boundary});

    // Older outstanding requests remain eligible for a later server acceptance,
    // but neither their rejection nor an older ACK can undo this direct event.
    project(*player);
}

} // namespace companion
