#include "companion/component/behavior/InteractAnimation/ServerInteractSwingBehavior.h"

#include "companion/component/behavior/InteractAnimation/ServerInteractSwingAttempt.h"
#include "companion/component/behavior/InteractAnimation/ServerInteractSwingSession.h"

#include <mc/legacy/ActorRuntimeID.h>
#include <mc/network/ServerNetworkHandler.h>
#include <mc/network/packet/AnimatePacket.h>
#include <mc/server/ServerPlayer.h>

namespace companion {

std::optional<InteractSwingResultPacket>
ServerInteractSwingBehavior::request(ServerPlayer& player, InteractSwingRequestPacket const& request) {
    if (player.isClientSide() || player.mRemoved) return std::nullopt;

    std::uint64_t const actorId = player.getRuntimeID();
    if (actorId == 0) return std::nullopt;

    auto& session = ServerInteractSwingSession::getInstance();

    auto const sequence = session.acceptRequest(player, request);
    if (!sequence) return std::nullopt;

    auto const owner = player.getEntityContext().getWeakRef();
    // Native swing reaches the component's exported hook, which reads this
    // server player's selected hand and computes effects from server state.
    ServerInteractSwingAttempt::RequestScope requestScope(player, request.mSource, request.mHand);

    bool const accepted = player.swing(request.mSource, request.mHand);
    auto       alive    = owner.tryUnwrap();
    if (!alive || &*alive != &player || player.mRemoved || player.getRuntimeID() != ActorRuntimeID{actorId}
        || session.nonce(player) != request.mNonce) {
        return std::nullopt;
    }

    InteractSwingResultPacket result;
    result.mNonce     = request.mNonce;
    result.mRequestId = request.mRequestId;
    result.mSequence  = *sequence;
    result.mActorId   = actorId;
    result.mSource    = request.mSource;
    result.mHand      = request.mHand;
    result.mAccepted  = accepted;
    if (accepted) {
        result.mState = InteractSwingOperation::state(player);
        // An event callback can replace this start with another accepted swing.
        // Return the actual current snapshot, including its hand, rather than
        // relabeling that newer state with the request's old hand.
        if (result.mState) result.mHand = result.mState->mHand;
    }

    return result;
}

bool ServerInteractSwingBehavior::vanilla(
    ServerNetworkHandler&    server,
    NetworkIdentifier const& source,
    AnimatePacket const&     packet
) {
    if (!ServerInteractSwingSession::getInstance().isEnabled()
        || packet.mAction != AnimatePacketPayload::Action::Swing) {
        return false;
    }

    std::optional<ActorSwingSource> const& swingSource = packet.mSwingSource;
    if (!swingSource
        || (*swingSource != ActorSwingSource::Build && *swingSource != ActorSwingSource::Interact
            && *swingSource != ActorSwingSource::UseItem && *swingSource != ActorSwingSource::ThrowItem)) {
        return false;
    }
    auto* player = server._getServerPlayer(source, packet.mSenderSubId);

    ActorRuntimeID const& actorId = packet.mRuntimeId;
    if (!player || player->isClientSide() || player->mRemoved || player->getRuntimeID() != actorId
        || player->getClientSubId() != packet.mSenderSubId || static_cast<unsigned>(packet.mSenderSubId) > 3) {
        return false;
    }

    // Native handle performs this same main-hand virtual call, then relays the
    // old packet regardless of its result. Our exported swing hook owns delivery
    // for these four sources, including suppression by NONE/native eligibility.
    (void)player->swing(*swingSource, HandSlot::Mainhand);
    return true;
}

} // namespace companion
