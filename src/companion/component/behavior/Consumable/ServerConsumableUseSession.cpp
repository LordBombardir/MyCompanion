#include "companion/component/behavior/Consumable/ServerConsumableUseSession.h"

#include <mc/legacy/ActorRuntimeID.h>
#include <mc/server/ServerPlayer.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/Tick.h>

#include <algorithm>
#include <limits>

namespace companion {

ServerConsumableUseSession& ServerConsumableUseSession::getInstance() {
    static ServerConsumableUseSession session;
    return session;
}

void ServerConsumableUseSession::setEnabled(bool enabled) {
    std::lock_guard lock(mMutex);
    if (mEnabled == enabled) return;

    mEnabled = enabled;
    mPeers.clear();
    mPublishers.clear();
    // Sequences are not reused across runtime disable/enable cycles.
}

ServerConsumableUseSession::Peer* ServerConsumableUseSession::findPeer(ServerPlayer const& player) {
    if (!mEnabled || player.isClientSide() || player.mRemoved) return nullptr;

    auto found = mPeers.find(&player);
    if (found == mPeers.end()) return nullptr;

    auto owner = found->second.mOwner.tryUnwrap();
    if (!owner || &*owner != &player || found->second.mConnection.id != player.getNetworkIdentifier()
        || found->second.mConnection.subClientId != player.getClientSubId()) {
        mPeers.erase(found);
        return nullptr;
    }

    return &found->second;
}

std::optional<ConsumableUseWelcomePacket>
ServerConsumableUseSession::accept(ServerPlayer& player, ConsumableUseHelloPacket const& hello) {
    if (player.isClientSide() || player.mRemoved || hello.mVersion != kConsumableUseProtocolVersion || hello.mNonce == 0
        || hello.mSenderSubId != player.getClientSubId() || static_cast<unsigned>(hello.mSenderSubId) > 3)
        return std::nullopt;

    std::lock_guard lock(mMutex);
    if (!mEnabled) return std::nullopt;

    std::erase_if(mPeers, [](auto const& entry) { return !entry.second.mOwner.tryUnwrap(); });
    auto* peer = findPeer(player);

    auto const now = std::chrono::steady_clock::now();
    if (!peer) {
        mPeers.emplace(
            &player,
            Peer{
                player.getEntityContext().getWeakRef(),
                {player.getNetworkIdentifier(), player.getClientSubId()},
                hello.mNonce,
                now,
                1
        }
        );
    } else {
        if (hello.mNonce < peer->mNonce) return std::nullopt;
        if (now - peer->mWindow >= std::chrono::seconds(1)) {
            peer->mWindow = now;
            peer->mOffers = 0;
        }

        if (peer->mOffers >= 8) return std::nullopt;

        ++peer->mOffers;
        peer->mNonce = hello.mNonce;
    }

    ConsumableUseWelcomePacket welcome;
    welcome.mNonce = hello.mNonce;
    return welcome;
}

std::optional<std::uint64_t> ServerConsumableUseSession::nonce(ServerPlayer const& player) {
    std::lock_guard lock(mMutex);

    auto const* peer = findPeer(player);
    return peer ? std::optional{peer->mNonce} : std::nullopt;
}

ServerConsumableUseSession::Publisher* ServerConsumableUseSession::findPublisher(ServerPlayer const& player) {
    if (!mEnabled) return nullptr;

    auto found = mPublishers.find(&player);
    if (found == mPublishers.end()) return nullptr;

    auto owner = found->second.mOwner.tryUnwrap();
    if (!owner || &*owner != &player) {
        mPublishers.erase(found);
        return nullptr;
    }

    if (player.isClientSide() || player.mRemoved || found->second.mLevel != &player.getLevel()
        || player.getRuntimeID() != ActorRuntimeID{found->second.mActorId}) {
        mPublishers.erase(found);
        return nullptr;
    }

    return &found->second;
}

std::optional<ConsumableUseStatePacket> ServerConsumableUseSession::snapshot(ServerPlayer& player, bool force) {
    {
        std::lock_guard lock(mMutex);
        if (!mEnabled) return std::nullopt;
    }
    if (player.isClientSide() || player.mRemoved) return std::nullopt;

    auto const  owner       = player.getEntityContext().getWeakRef();
    auto const* level       = &player.getLevel();
    auto const  actorId     = static_cast<std::uint64_t>(player.getRuntimeID());
    auto const  dimensionId = player.getDimensionId();
    if (actorId == 0) return std::nullopt;

    std::uint64_t sequence;
    {
        std::lock_guard lock(mMutex);
        if (!mEnabled || mNextSequence == std::numeric_limits<std::uint64_t>::max()) return std::nullopt;

        std::erase_if(mPublishers, [](auto const& entry) { return !entry.second.mOwner.tryUnwrap(); });

        sequence = ++mNextSequence;

        if (auto* publisher = findPublisher(player)) {
            publisher->mIssued = sequence;
        } else {
            mPublishers.insert_or_assign(&player, Publisher{owner, level, actorId, sequence, {}, {}});
        }
    }

    // Reserve before invoking native getters. A nested start/stop publishes a
    // newer sequence and supersedes this preparation, including on the same tick.
    auto const state = ConsumableUseState::capture(player);
    if (state && !state->isValid()) return std::nullopt;

    auto alive = owner.tryUnwrap();
    if (!alive || &*alive != &player || player.mRemoved || &player.getLevel() != level
        || player.getDimensionId() != dimensionId || player.getRuntimeID() != ActorRuntimeID{actorId}) {
        return std::nullopt;
    }

    auto const tick = player.getLevel().getCurrentTick().tickID;

    std::lock_guard lock(mMutex);

    auto* publisher = findPublisher(player);
    if (!publisher || publisher->mIssued != sequence) return std::nullopt;

    if (!state && !publisher->mLastState) return std::nullopt;

    // Repeat active states so late joins, newly relevant observers and item NBT
    // arriving after an earlier snapshot can recover without a new use action.
    if (!force && state && publisher->mLastState && publisher->mLastTick && tick >= *publisher->mLastTick
        && tick - *publisher->mLastTick < 5 && state->mAnimation == publisher->mLastState->mAnimation
        && state->mDuration == publisher->mLastState->mDuration) {
        return std::nullopt;
    }

    publisher->mLastTick  = tick;
    publisher->mLastState = state;
    ConsumableUseStatePacket packet;
    packet.mSequence = sequence;
    packet.mActorId  = actorId;
    packet.mState    = state;
    return packet;
}

bool ServerConsumableUseSession::isCurrent(ServerPlayer const& player, std::uint64_t sequence) {
    std::lock_guard lock(mMutex);

    auto const* publisher = findPublisher(player);
    return publisher && sequence != 0 && publisher->mIssued == sequence;
}

} // namespace companion
