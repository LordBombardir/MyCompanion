#include "companion/component/behavior/InteractAnimation/ServerInteractSwingBroadcast.h"

#include "companion/component/behavior/InteractAnimation/InteractSwingPackets.h"
#include "companion/component/behavior/InteractAnimation/ServerInteractSwingSession.h"

#include <mc/legacy/ActorRuntimeID.h>
#include <mc/network/MinecraftPackets.h>
#include <mc/network/packet/AnimatePacket.h>
#include <mc/server/ServerPlayer.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/dimension/Dimension.h>

#include <vector>

namespace companion {

namespace {

bool sendAccepted(ServerPlayer const& owner, InteractSwingResultPacket const& result) {
    auto& sessions = ServerInteractSwingSession::getInstance();
    if (!sessions.beginBroadcast(owner, result.mSequence)) {
        return false;
    }

    bool ownerDelivered = false;

    auto const dimensionId = owner.getDimensionId();
    auto&      dimension   = owner.getDimension();

    auto const ownerRef = owner.getEntityContext().getWeakRef();

    std::vector<WeakEntityRef> recipients{ownerRef};

    auto const& level = owner.getLevel();
    // Capture recipients before sending: local transport may re-enter the world
    // and change the level's player list while a packet is being delivered.
    dimension.forEachPlayer([&](Player& player) {
        if (&player != &owner && !player.mRemoved && !player.isClientSide() && player.getDimensionId() == dimensionId
            && dimension.isActorRelevantForPlayer(player, owner)) {
            recipients.push_back(player.getEntityContext().getWeakRef());
        }

        return true;
    });

    for (auto const& recipient : recipients) {
        auto aliveOwner = ownerRef.tryUnwrap();
        if (!aliveOwner || &*aliveOwner != &owner || owner.mRemoved || owner.getDimensionId() != dimensionId
            || &owner.getLevel() != &level || &owner.getDimension() != &dimension
            || owner.getRuntimeID() != ActorRuntimeID{result.mActorId}
            || !sessions.isCurrentBroadcast(owner, result.mSequence)) {
            break;
        }

        auto alive = recipient.tryUnwrap();
        if (!alive || alive->mRemoved || !alive->isPlayer() || alive->isClientSide()
            || alive->getDimensionId() != dimensionId || &alive->getLevel() != &level) {
            continue;
        }

        // The originating level is a server level, whose players are ServerPlayer
        // instances (including simulated players). The weak ref pins this owner.
        auto& player = static_cast<ServerPlayer&>(*alive);
        if (&player != &owner && !dimension.isActorRelevantForPlayer(player, owner)) continue;

        if (InteractSwingResultPacket::canSendTo(player)) {
            auto notification = result;

            if (&player != &owner) notification.mRequestId = 0;
            else ownerDelivered = true;

            notification.sendTo(player);
        } else if (&player != &owner) {
            auto packet = MinecraftPackets::createPacket(MinecraftPacketIds::Animate);
            if (!packet) continue;

            auto& animate        = static_cast<AnimatePacket&>(*packet);
            animate.mRuntimeId   = ActorRuntimeID{result.mActorId};
            animate.mAction      = AnimatePacketPayload::Action::Swing;
            animate.mData        = 0.0f;
            animate.mSwingSource = result.mSource;
            player.sendNetworkPacket(animate);
        }
    }

    return ownerDelivered;
}

} // namespace

void ServerInteractSwingBroadcast::send(ServerPlayer const& owner, InteractSwingResultPacket const& result) {
    auto& sessions = ServerInteractSwingSession::getInstance();
    if (!result.isValid() || owner.isClientSide() || owner.mRemoved
        || owner.getRuntimeID() != ActorRuntimeID{result.mActorId} || !sessions.isIssued(owner, result.mSequence)) {
        return;
    }

    if (!result.mAccepted) {
        if (InteractSwingResultPacket::canSendTo(owner)) result.sendTo(owner);
        return;
    }

    // A nested direct start already supplied the newer state. Still acknowledge
    // the original request so its client's pending ticket does not time out.
    if (sessions.isSupersededBroadcast(owner, result.mSequence)) {
        if (InteractSwingResultPacket::canSendTo(owner)) result.sendTo(owner);
        return;
    }

    if (!sendAccepted(owner, result) && sessions.isSupersededBroadcast(owner, result.mSequence)) {
        // Relevance collection can re-enter before the first owner send. The
        // newer event cancels old observers, but must not strand this ticket.
        if (InteractSwingResultPacket::canSendTo(owner)) result.sendTo(owner);
    }
}

void ServerInteractSwingBroadcast::sendDirect(
    ServerPlayer const&               owner,
    std::uint64_t                     sequence,
    ActorSwingSource                  source,
    HandSlot                          hand,
    std::optional<InteractSwingState> state
) {
    if (owner.isClientSide() || owner.mRemoved || (hand != HandSlot::Mainhand && hand != HandSlot::Offhand)
        || (source != ActorSwingSource::Interact && source != ActorSwingSource::Build
            && source != ActorSwingSource::UseItem && source != ActorSwingSource::ThrowItem)
        || (state && (!state->isReplicable() || state->mHand != hand))) {
        return;
    }

    InteractSwingResultPacket event;
    event.mActorId  = owner.getRuntimeID();
    event.mSequence = sequence;
    event.mSource   = source;
    event.mHand     = hand;
    event.mAccepted = true;
    event.mState    = std::move(state);
    sendAccepted(owner, event);
}

} // namespace companion
