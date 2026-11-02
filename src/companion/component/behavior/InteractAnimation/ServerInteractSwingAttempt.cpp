#include "companion/component/behavior/InteractAnimation/ServerInteractSwingAttempt.h"

#include "companion/component/behavior/InteractAnimation/ServerInteractSwingBroadcast.h"
#include "companion/component/behavior/InteractAnimation/ServerInteractSwingSession.h"
#include <mc/legacy/ActorRuntimeID.h>
#include <mc/server/ServerPlayer.h>

namespace companion {

thread_local ServerInteractSwingAttempt::RequestScope* ServerInteractSwingAttempt::mRequest = nullptr;

ServerInteractSwingAttempt::RequestScope::RequestScope(ServerPlayer& player, ActorSwingSource source, HandSlot hand)
: mPlayer(player),
  mSource(source),
  mHand(hand),
  mPrevious(mRequest) {
    mRequest = this;
}

ServerInteractSwingAttempt::RequestScope::~RequestScope() { mRequest = mPrevious; }

ServerInteractSwingAttempt::ServerInteractSwingAttempt(ServerPlayer& player, ActorSwingSource source, HandSlot hand)
: mPlayer(player),
  mSource(source),
  mHand(hand) {
    // Consume only the request's first exported swing entry. A genuinely nested
    // start, even with identical arguments, is a separate authoritative event.
    for (auto* request = mRequest; request; request = request->mPrevious) {
        if (&request->mPlayer != &player) continue;
        if (!request->mConsumed && request->mSource == source && request->mHand == hand) {
            request->mConsumed = true;
            return;
        }

        break;
    }

    if ((source != ActorSwingSource::Build && source != ActorSwingSource::Interact
         && source != ActorSwingSource::UseItem && source != ActorSwingSource::ThrowItem)
        || (hand != HandSlot::Mainhand && hand != HandSlot::Offhand)) {
        return;
    }

    auto& session = ServerInteractSwingSession::getInstance();

    mSequence = session.reserveDirect(player);
    if (!mSequence) return;

    mOwner   = player.getEntityContext().getWeakRef();
    mLevel   = &player.getLevel();
    mActorId = player.getRuntimeID();
    mNonce   = session.nonce(player);
}

void ServerInteractSwingAttempt::finish(bool accepted) {
    if (!accepted || !mSequence || !mOwner) return;

    auto entity = mOwner->tryUnwrap();
    if (!entity || &*entity != &mPlayer || mPlayer.mRemoved || &mPlayer.getLevel() != mLevel
        || static_cast<std::uint64_t>(mPlayer.getRuntimeID()) != mActorId
        || ServerInteractSwingSession::getInstance().nonce(mPlayer) != mNonce) {
        return;
    }

    auto state = InteractSwingOperation::state(mPlayer);
    ServerInteractSwingBroadcast::sendDirect(mPlayer, *mSequence, mSource, state ? state->mHand : mHand, state);
}

} // namespace companion
