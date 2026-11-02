#include "companion/component/behavior/InteractAnimation/ServerInteractSwingSession.h"

#include "companion/component/behavior/InteractAnimation/InteractSwingPackets.h"

#include <mc/legacy/ActorRuntimeID.h>
#include <mc/server/ServerPlayer.h>

#include <algorithm>
#include <limits>

namespace companion {

ServerInteractSwingSession& ServerInteractSwingSession::getInstance() {
    static ServerInteractSwingSession session;
    return session;
}

void ServerInteractSwingSession::setEnabled(bool enabled) {
    std::lock_guard lock(mMutex);
    if (mEnabled == enabled) return;

    mEnabled = enabled;
    mPeers.clear();
    mBroadcasts.clear();
}

bool ServerInteractSwingSession::isEnabled() {
    std::lock_guard lock(mMutex);
    return mEnabled;
}

std::optional<InteractSwingWelcomePacket>
ServerInteractSwingSession::accept(ServerPlayer& player, InteractSwingHelloPacket const& hello) {
    if (player.isClientSide() || player.mRemoved || hello.mVersion != kInteractSwingProtocolVersion || hello.mNonce == 0
        || hello.mSenderSubId != player.getClientSubId() || static_cast<unsigned>(hello.mSenderSubId) > 3) {
        return std::nullopt;
    }

    std::lock_guard lock(mMutex);
    if (!mEnabled) return std::nullopt;

    std::erase_if(mPeers, [](auto const& entry) { return !entry.second.mOwner.tryUnwrap(); });

    auto found = mPeers.find(&player);
    if (found != mPeers.end()) {
        auto owner = found->second.mOwner.tryUnwrap();
        if (!owner || &*owner != &player || found->second.mConnection.id != player.getNetworkIdentifier()
            || found->second.mConnection.subClientId != player.getClientSubId()) {
            mPeers.erase(found);
            found = mPeers.end();
        }
    }

    auto const now = std::chrono::steady_clock::now();
    if (found == mPeers.end()) {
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
        auto& peer = found->second;
        if (hello.mNonce < peer.mNonce) return std::nullopt;

        if (now - peer.mWindow >= std::chrono::seconds(1)) {
            peer.mWindow = now;
            peer.mOffers = 0;
        }

        if (peer.mOffers >= 8) return std::nullopt;

        ++peer.mOffers;
        if (peer.mNonce != hello.mNonce) {
            peer.mNonce       = hello.mNonce;
            peer.mLastRequest = 0;
        }
    }

    InteractSwingWelcomePacket welcome;
    welcome.mNonce = hello.mNonce;
    return welcome;
}

std::optional<std::uint64_t> ServerInteractSwingSession::nonce(ServerPlayer const& player) {
    std::lock_guard lock(mMutex);
    auto const*     peer = findPeer(player);
    return peer ? std::optional{peer->mNonce} : std::nullopt;
}

ServerInteractSwingSession::Peer* ServerInteractSwingSession::findPeer(ServerPlayer const& player) {
    if (!mEnabled || player.isClientSide() || player.mRemoved) return nullptr;

    auto const found = mPeers.find(&player);
    if (found == mPeers.end()) return nullptr;

    auto owner = found->second.mOwner.tryUnwrap();
    if (!owner || &*owner != &player || found->second.mConnection.id != player.getNetworkIdentifier()
        || found->second.mConnection.subClientId != player.getClientSubId()) {
        mPeers.erase(found);
        return nullptr;
    }

    return &found->second;
}

std::optional<std::uint64_t>
ServerInteractSwingSession::acceptRequest(ServerPlayer const& player, InteractSwingRequestPacket const& request) {
    if (!request.isValid() || request.mSenderSubId != player.getClientSubId()
        || static_cast<unsigned>(request.mSenderSubId) > 3)
        return std::nullopt;

    std::lock_guard lock(mMutex);

    auto* peer = findPeer(player);
    if (!peer || peer->mNonce != request.mNonce || request.mRequestId <= peer->mLastRequest
        || mNextSequence == std::numeric_limits<std::uint64_t>::max()) {
        return std::nullopt;
    }

    auto const now = std::chrono::steady_clock::now();
    if (now - peer->mRequestWindow >= std::chrono::seconds(1)) {
        peer->mRequestWindow = now;
        peer->mRequests      = 0;
    }

    if (peer->mRequests >= 120) return std::nullopt;

    ++peer->mRequests;
    peer->mLastRequest = request.mRequestId;
    return issue(player);
}

bool ServerInteractSwingSession::beginBroadcast(
    ServerPlayer const& player,
    std::uint64_t       nonce,
    std::uint64_t       sequence
) {
    std::lock_guard lock(mMutex);

    auto* peer = findPeer(player);
    return peer && peer->mNonce == nonce && claimBroadcast(player, sequence);
}

bool ServerInteractSwingSession::isCurrentBroadcast(
    ServerPlayer const& player,
    std::uint64_t       nonce,
    std::uint64_t       sequence
) {
    std::lock_guard lock(mMutex);

    auto const* peer  = findPeer(player);
    auto const* owner = findBroadcastOwner(player);
    return peer && peer->mNonce == nonce && owner && sequence != 0 && owner->mLast == sequence;
}

ServerInteractSwingSession::BroadcastOwner* ServerInteractSwingSession::findBroadcastOwner(ServerPlayer const& player) {
    if (!mEnabled || player.isClientSide() || player.mRemoved) return nullptr;

    auto found = mBroadcasts.find(&player);
    if (found == mBroadcasts.end()) return nullptr;

    auto entity = found->second.mOwner.tryUnwrap();
    if (!entity || &*entity != &player || found->second.mConnection.id != player.getNetworkIdentifier()
        || found->second.mConnection.subClientId != player.getClientSubId()
        || found->second.mActorId != static_cast<std::uint64_t>(player.getRuntimeID())
        || found->second.mLevel != &player.getLevel()) {
        mBroadcasts.erase(found);
        return nullptr;
    }

    return &found->second;
}

std::uint64_t ServerInteractSwingSession::issue(ServerPlayer const& player) {
    auto const sequence = ++mNextSequence;
    if (auto* owner = findBroadcastOwner(player)) {
        owner->mIssued = sequence;
    } else {
        std::erase_if(mBroadcasts, [](auto const& entry) { return !entry.second.mOwner.tryUnwrap(); });
        mBroadcasts.emplace(
            &player,
            BroadcastOwner{
                player.getEntityContext().getWeakRef(),
                {player.getNetworkIdentifier(), player.getClientSubId()},
                &player.getLevel(),
                static_cast<std::uint64_t>(player.getRuntimeID()),
                sequence,
                sequence
        }
        );
    }

    return sequence;
}

bool ServerInteractSwingSession::claimBroadcast(ServerPlayer const& player, std::uint64_t sequence) {
    auto* owner = findBroadcastOwner(player);
    if (!owner || sequence < owner->mFirst || sequence > owner->mIssued || sequence <= owner->mLast) return false;

    owner->mLast = sequence;
    return true;
}

std::optional<std::uint64_t> ServerInteractSwingSession::reserveDirect(ServerPlayer const& player) {
    std::lock_guard lock(mMutex);
    if (!mEnabled || player.isClientSide() || player.mRemoved || static_cast<std::uint64_t>(player.getRuntimeID()) == 0
        || mNextSequence == std::numeric_limits<std::uint64_t>::max()) {
        return std::nullopt;
    }

    return issue(player);
}

bool ServerInteractSwingSession::beginDirectBroadcast(ServerPlayer const& player, std::uint64_t sequence) {
    std::lock_guard lock(mMutex);
    return claimBroadcast(player, sequence);
}

bool ServerInteractSwingSession::isSupersededBroadcast(
    ServerPlayer const& player,
    std::uint64_t       nonce,
    std::uint64_t       sequence
) {
    std::lock_guard lock(mMutex);

    auto const* peer  = findPeer(player);
    auto const* owner = findBroadcastOwner(player);
    return peer && peer->mNonce == nonce && owner && sequence >= owner->mFirst && sequence <= owner->mIssued
        && sequence < owner->mLast;
}

bool ServerInteractSwingSession::isCurrentDirectBroadcast(ServerPlayer const& player, std::uint64_t sequence) {
    std::lock_guard lock(mMutex);

    auto const* owner = findBroadcastOwner(player);
    return owner && sequence != 0 && owner->mLast == sequence;
}

} // namespace companion
