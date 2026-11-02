#include "companion/component/behavior/InteractAnimation/ClientInteractSwingBehavior.h"

#include "companion/component/behavior/InteractAnimation/ClientInteractSwingPrediction.h"
#include "companion/component/behavior/InteractAnimation/ClientInteractSwingSession.h"
#include "companion/component/behavior/InteractAnimation/InteractSwingPackets.h"

#include <mc/client/game/IClientInstance.h>
#include <mc/client/multiplayer/ClientLevel.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/legacy/ActorRuntimeID.h>
#include <mc/world/actor/Mob.h>

namespace companion {

void ClientInteractSwingBehavior::receive(IClientInstance& client, InteractSwingResultPacket const& result) {
    // Request acknowledgements belong to local prediction, not observer replay.
    if (!result.mAccepted || result.mRequestId != 0) return;

    auto* level = client.getLevel();
    auto* local = client.getLocalPlayer();
    if (!level || !level->isClientSide() || !local || local->mRemoved || &local->getLevel() != level) return;

    if (static_cast<std::uint64_t>(local->getRuntimeID()) == result.mActorId) {
        auto prediction = ClientInteractSwingSession::getInstance().prediction(client);
        if (prediction) prediction->receiveDirect(result);

        return;
    }

    auto* actor = level->getRuntimeEntity(ActorRuntimeID{result.mActorId}, false);
    if (!actor || actor == local || actor->mRemoved || !actor->isClientSide() || !actor->isPlayer()
        || actor->isLocalPlayer() || actor->getDimensionId() != local->getDimensionId() || client.getLevel() != level)
        return;

    auto& mob     = static_cast<Mob&>(*actor);
    auto& session = ClientInteractSwingSession::getInstance();
    if (!session.acceptResult(client, *level, mob, result)) return;

    std::function<bool()> const current = [&] {
        return session.nonce(client) == result.mNonce && client.getLevel() == level;
    };
    auto const start = [&] { return mob.swing(result.mSource, result.mHand); };

    if (result.mState) {
        (void)InteractSwingOperation::runReplicated(mob, result.mSource, *result.mState, start, &current);
    } else {
        (void)InteractSwingOperation::runReplicatedNative(mob, result.mSource, result.mHand, start, &current);
    }
}

} // namespace companion
