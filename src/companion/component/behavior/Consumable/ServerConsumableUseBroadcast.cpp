#include "companion/component/behavior/Consumable/ServerConsumableUseBroadcast.h"

#include "companion/component/behavior/Consumable/ServerConsumableUseSession.h"

#include <mc/legacy/ActorRuntimeID.h>
#include <mc/server/ServerPlayer.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/dimension/Dimension.h>

#include <vector>

namespace companion {
namespace {

void send(ServerPlayer& owner, ConsumableUseStatePacket const& state) {
    auto&       sessions    = ServerConsumableUseSession::getInstance();
    auto const  ownerRef    = owner.getEntityContext().getWeakRef();
    auto const* level       = &owner.getLevel();
    auto const  dimensionId = owner.getDimensionId();
    auto&       dimension   = owner.getDimension();

    std::vector<WeakEntityRef> recipients;
    dimension.forEachPlayer([&](Player& player) {
        if (&player != &owner && !player.mRemoved && !player.isClientSide() && player.getDimensionId() == dimensionId
            && dimension.isActorRelevantForPlayer(player, owner)) {
            recipients.push_back(player.getEntityContext().getWeakRef());
        }

        return true;
    });

    // Snapshot the player list first; local delivery may synchronously re-enter
    // the world, alter relevance, stop use or publish a newer state.
    for (auto const& recipient : recipients) {
        auto aliveOwner = ownerRef.tryUnwrap();
        if (!aliveOwner || &*aliveOwner != &owner || owner.mRemoved || &owner.getLevel() != level
            || owner.getDimensionId() != dimensionId || &owner.getDimension() != &dimension
            || owner.getRuntimeID() != ActorRuntimeID{state.mActorId} || !sessions.isCurrent(owner, state.mSequence)) {
            break;
        }

        auto alive = recipient.tryUnwrap();
        if (!alive || !alive->isPlayer() || alive->mRemoved || alive->isClientSide() || &alive->getLevel() != level
            || alive->getDimensionId() != dimensionId) {
            continue;
        }

        auto& player = static_cast<ServerPlayer&>(*alive);
        if (!dimension.isActorRelevantForPlayer(player, owner)) continue;

        auto const nonce = sessions.nonce(player);
        if (!nonce) continue;

        // Relevance queries can also re-enter before the send.
        aliveOwner = ownerRef.tryUnwrap();
        if (!aliveOwner || &*aliveOwner != &owner || owner.mRemoved || &owner.getLevel() != level
            || owner.getDimensionId() != dimensionId || &owner.getDimension() != &dimension
            || !sessions.isCurrent(owner, state.mSequence)) {
            break;
        }

        alive = recipient.tryUnwrap();
        if (!alive || &*alive != &player || player.mRemoved || player.isClientSide() || &player.getLevel() != level
            || player.getDimensionId() != dimensionId || sessions.nonce(player) != nonce) {
            continue;
        }

        auto packet   = state;
        packet.mNonce = *nonce;
        packet.sendTo(player);
    }
}

} // namespace

void ServerConsumableUseBroadcast::tick(Player& player, bool force) {
    if (player.isClientSide() || player.mRemoved) return;

    // Server-level players are ServerPlayer instances, including simulated ones.
    auto& owner = static_cast<ServerPlayer&>(player);

    try {
        if (auto state = ServerConsumableUseSession::getInstance().snapshot(owner, force)) {
            send(owner, *state);
        }
    } catch (...) {
        // Presentation failure cannot interrupt native item use or consumption.
        // A later heartbeat can supply the current pose to the observer.
    }
}

} // namespace companion
