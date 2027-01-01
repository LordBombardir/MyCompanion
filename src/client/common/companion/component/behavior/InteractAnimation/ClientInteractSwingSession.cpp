#include "companion/component/behavior/InteractAnimation/ClientInteractSwingSession.h"

#include "companion/component/behavior/InteractAnimation/ClientInteractSwingBehavior.h"
#include "companion/component/behavior/InteractAnimation/ClientInteractSwingPrediction.h"
#include "companion/component/behavior/InteractAnimation/InteractSwingPackets.h"

#include <mc/client/game/IClientInstance.h>
#include <mc/client/multiplayer/ClientLevel.h>
#include <mc/world/actor/Mob.h>

#include <algorithm>
#include <limits>

namespace companion {

ClientInteractSwingSession& ClientInteractSwingSession::getInstance() {
    static ClientInteractSwingSession session;
    return session;
}

void ClientInteractSwingSession::setEnabled(bool enabled) {
    std::lock_guard lock(mMutex);
    if (mEnabled == enabled) return;

    mEnabled = enabled;
    mConnections.clear();
}

void ClientInteractSwingSession::beginConnection(
    NetworkIdentifier const& source,
    NetEventCallback&        callback,
    IClientInstance&         client
) {
    auto const      subId = client.getClientSubId();
    ILevel const*   level = client.getLevel();
    std::lock_guard lock(mMutex);
    std::erase_if(mConnections, [&](auto const& entry) {
        return entry.mCallback == &callback || entry.mClient == &client;
    });

    if (!mEnabled || static_cast<unsigned>(subId) > 3 || mConnections.size() >= 4
        || mNextGeneration == std::numeric_limits<std::uint64_t>::max()) {
        return;
    }

    auto const generation = ++mNextGeneration;
    mConnections.push_back(
        {source,
         &callback,
         &client,
         subId,
         generation,
         level,
         {},
         std::make_shared<ClientInteractSwingPrediction>(client, level, generation)}
    );
}

void ClientInteractSwingSession::endConnection(NetEventCallback& callback) {
    std::lock_guard lock(mMutex);
    std::erase_if(mConnections, [&](auto const& entry) { return entry.mCallback == &callback; });
}

std::optional<std::uint64_t> ClientInteractSwingSession::generation(IClientInstance const& client) {
    std::lock_guard lock(mMutex);
    if (!mEnabled) return std::nullopt;

    auto const found = std::find_if(mConnections.begin(), mConnections.end(), [&](auto const& entry) {
        return entry.mClient == &client;
    });
    return found == mConnections.end() ? std::nullopt : std::optional{found->mGeneration};
}

std::shared_ptr<ClientInteractSwingPrediction> ClientInteractSwingSession::prediction(IClientInstance const& client) {
    std::lock_guard lock(mMutex);
    if (!mEnabled) return {};

    auto const found = std::find_if(mConnections.begin(), mConnections.end(), [&](auto const& entry) {
        return entry.mClient == &client;
    });
    return found == mConnections.end() ? nullptr : found->mPrediction;
}

std::uint64_t ClientInteractSwingSession::reserveRequestId(IClientInstance const& client, std::uint64_t generation) {
    std::lock_guard lock(mMutex);
    if (!mEnabled || mNextRequest == std::numeric_limits<std::uint64_t>::max()) return 0;

    // StartGame can rebind the client without a new server-side player. Keep
    // request IDs increasing across local connection generations as well.
    bool const current = std::any_of(mConnections.begin(), mConnections.end(), [&](auto const& entry) {
        return entry.mClient == &client && entry.mGeneration == generation;
    });
    return current ? ++mNextRequest : 0;
}

void ClientInteractSwingSession::retire(IClientInstance const& client, std::uint64_t generation) {
    std::lock_guard lock(mMutex);
    std::erase_if(mConnections, [&](auto const& entry) {
        return entry.mClient == &client && entry.mGeneration == generation;
    });
}

void ClientInteractSwingSession::receive(
    NetworkIdentifier const&         source,
    NetEventCallback&                callback,
    InteractSwingResultPacket const& result
) {
    if (!result.isValid() || result.mSenderSubId != SubClientId::Server) return;
    IClientInstance*                               client     = nullptr;
    SubClientId                                    subId      = SubClientId::PrimaryClient;
    std::uint64_t                                  generation = 0;
    std::shared_ptr<ClientInteractSwingPrediction> pending;
    {
        std::lock_guard lock(mMutex);
        if (!mEnabled) return;

        auto const found = std::find_if(mConnections.begin(), mConnections.end(), [&](auto const& entry) {
            return entry.mCallback == &callback && entry.mServer == source;
        });

        if (found == mConnections.end()) return;
        client     = found->mClient;
        subId      = found->mSubId;
        generation = found->mGeneration;
        if (result.mRequestId != 0) pending = found->mPrediction;
    }

    if (!client || client->getClientSubId() != subId) return;

    // Game calls can re-enter networking. Revalidate the session/world when
    // claiming the actor sequence, and never hold a session lock during swing.
    if (result.mRequestId != 0) {
        if (pending) pending->receive(result);
    } else {
        ClientInteractSwingBehavior::receive(*client, generation, result);
    }
}

bool ClientInteractSwingSession::acceptResult(
    IClientInstance const&           client,
    ILevel const&                    level,
    Mob&                             actor,
    std::uint64_t                    generation,
    InteractSwingResultPacket const& result
) {
    std::lock_guard lock(mMutex);
    if (!mEnabled) return false;

    auto const found = std::find_if(mConnections.begin(), mConnections.end(), [&](auto const& entry) {
        return entry.mClient == &client && entry.mGeneration == generation;
    });
    if (found == mConnections.end() || (found->mLevel && found->mLevel != &level)) return false;

    auto& sequences = found->mSequences;
    auto  previous  = sequences.find(result.mActorId);
    if (previous != sequences.end() && result.mSequence <= previous->second.mValue) return false;
    if (previous == sequences.end() && sequences.size() >= 4096) {
        phmap::erase_if(sequences, [](auto const& entry) { return !entry.second.mOwner.tryUnwrap(); });
        if (sequences.size() >= 4096) return false;
    }

    found->mLevel = &level;

    sequences.insert_or_assign(result.mActorId, Sequence{actor.getEntityContext().getWeakRef(), result.mSequence});
    return true;
}

} // namespace companion
