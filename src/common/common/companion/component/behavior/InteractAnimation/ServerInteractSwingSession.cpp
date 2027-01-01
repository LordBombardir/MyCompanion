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
    mRequestHistory.clear();
    mBroadcasts.clear();
}

bool ServerInteractSwingSession::isEnabled() {
    std::lock_guard lock(mMutex);
    return mEnabled;
}

ServerInteractSwingSession::RequestHistory* ServerInteractSwingSession::findRequestHistory(ServerPlayer const& player) {
    auto const found = mRequestHistory.find(&player);
    if (found == mRequestHistory.end()) return nullptr;

    auto owner = found->second.mOwner.tryUnwrap();
    if (!owner || &*owner != &player || found->second.mConnection.id != player.getNetworkIdentifier()
        || found->second.mConnection.subClientId != player.getClientSubId()) {
        mRequestHistory.erase(found);
        return nullptr;
    }

    return &found->second;
}

std::optional<std::uint64_t>
ServerInteractSwingSession::acceptRequest(ServerPlayer const& player, InteractSwingRequestPacket const& request) {
    if (!request.isValid() || player.isClientSide() || player.mRemoved
        || request.mSenderSubId != player.getClientSubId() || static_cast<unsigned>(request.mSenderSubId) > 3
        || player.getRuntimeID() != ActorRuntimeID{request.mActorId}) {
        return std::nullopt;
    }

    std::lock_guard lock(mMutex);
    if (!mEnabled || mNextSequence == std::numeric_limits<std::uint64_t>::max()) return std::nullopt;

    auto* history = findRequestHistory(player);
    if (!history) {
        phmap::erase_if(mRequestHistory, [](auto const& entry) { return !entry.second.mOwner.tryUnwrap(); });
        auto const inserted = mRequestHistory
                                  .try_emplace(
                                      &player,
                                      RequestHistory{
                                          player.getEntityContext().getWeakRef(),
                                          {player.getNetworkIdentifier(), player.getClientSubId()}
        }
                                  )
                                  .first;
        history             = &inserted->second;
    }
    if (request.mRequestId <= history->mLastRequest) return std::nullopt;

    auto const now = std::chrono::steady_clock::now();
    if (now - history->mRequestWindow >= std::chrono::seconds(1)) {
        history->mRequestWindow = now;
        history->mRequests      = 0;
    }

    if (history->mRequests >= 120) return std::nullopt;

    ++history->mRequests;
    history->mLastRequest = request.mRequestId;
    return issue(player);
}

bool ServerInteractSwingSession::isIssued(ServerPlayer const& player, std::uint64_t sequence) {
    std::lock_guard lock(mMutex);
    auto const*     owner = findBroadcastOwner(player);
    return owner && sequence >= owner->mFirst && sequence <= owner->mIssued;
}

bool ServerInteractSwingSession::isCurrentBroadcast(ServerPlayer const& player, std::uint64_t sequence) {
    std::lock_guard lock(mMutex);
    auto const*     owner = findBroadcastOwner(player);
    return owner && sequence != 0 && owner->mLast == sequence;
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
        phmap::erase_if(mBroadcasts, [](auto const& entry) { return !entry.second.mOwner.tryUnwrap(); });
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

bool ServerInteractSwingSession::beginBroadcast(ServerPlayer const& player, std::uint64_t sequence) {
    std::lock_guard lock(mMutex);
    auto*           owner = findBroadcastOwner(player);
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

bool ServerInteractSwingSession::isSupersededBroadcast(ServerPlayer const& player, std::uint64_t sequence) {
    std::lock_guard lock(mMutex);

    auto const* owner = findBroadcastOwner(player);
    return owner && sequence >= owner->mFirst && sequence <= owner->mIssued && sequence < owner->mLast;
}

} // namespace companion
