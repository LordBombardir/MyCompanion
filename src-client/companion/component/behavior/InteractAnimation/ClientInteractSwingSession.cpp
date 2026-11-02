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
    // Never reuse a nonce across reconnects or a runtime disable/enable cycle.
}

void ClientInteractSwingSession::beginConnection(
    NetworkIdentifier const& source,
    NetEventCallback&        callback,
    IClientInstance&         client
) {
    InteractSwingHelloPacket hello;

    auto const    subId = client.getClientSubId();
    ILevel const* level = client.getLevel();
    {
        std::lock_guard lock(mMutex);
        std::erase_if(mConnections, [&](auto const& entry) {
            return entry.mCallback == &callback || entry.mClient == &client;
        });

        if (!mEnabled || static_cast<unsigned>(subId) > 3 || mConnections.size() >= 4
            || mNextNonce == std::numeric_limits<std::uint64_t>::max()) {
            return;
        }

        hello.mSenderSubId = subId;
        hello.mNonce       = ++mNextNonce;
        mConnections.push_back(
            {source,
             &callback,
             &client,
             subId,
             hello.mNonce,
             false,
             level,
             {},
             std::make_shared<ClientInteractSwingPrediction>(client, level, hello.mNonce)}
        );
    }

    // Sending can synchronously re-enter the handler for a local server.
    // Publish the pending connection first and never hold its mutex while sending.
    try {
        hello.sendToServer();
    } catch (...) {
        std::lock_guard lock(mMutex);
        std::erase_if(mConnections, [&](auto const& entry) {
            return entry.mCallback == &callback && entry.mNonce == hello.mNonce;
        });

        throw;
    }
}

void ClientInteractSwingSession::endConnection(NetEventCallback& callback) {
    std::lock_guard lock(mMutex);
    std::erase_if(mConnections, [&](auto const& entry) { return entry.mCallback == &callback; });
}

void ClientInteractSwingSession::receive(
    NetworkIdentifier const&          source,
    NetEventCallback&                 callback,
    InteractSwingWelcomePacket const& welcome
) {
    if (welcome.mVersion != kInteractSwingProtocolVersion || welcome.mNonce == 0
        || welcome.mSenderSubId != SubClientId::Server) {
        return;
    }

    std::lock_guard lock(mMutex);
    if (!mEnabled) {
        return;
    }

    auto const found = std::find_if(mConnections.begin(), mConnections.end(), [&](auto const& entry) {
        return entry.mCallback == &callback && entry.mServer == source && entry.mNonce == welcome.mNonce;
    });
    if (found != mConnections.end()) found->mReady = true;
}

std::optional<std::uint64_t> ClientInteractSwingSession::nonce(IClientInstance const& client) {
    std::lock_guard lock(mMutex);
    if (!mEnabled) return std::nullopt;

    auto const found = std::find_if(mConnections.begin(), mConnections.end(), [&](auto const& entry) {
        return entry.mClient == &client && entry.mReady;
    });
    return found == mConnections.end() ? std::nullopt : std::optional{found->mNonce};
}

std::shared_ptr<ClientInteractSwingPrediction> ClientInteractSwingSession::prediction(IClientInstance const& client) {
    std::lock_guard lock(mMutex);
    if (!mEnabled) return {};

    auto const found = std::find_if(mConnections.begin(), mConnections.end(), [&](auto const& entry) {
        return entry.mClient == &client && entry.mReady;
    });
    return found == mConnections.end() ? nullptr : found->mPrediction;
}

void ClientInteractSwingSession::retire(IClientInstance const& client, std::uint64_t nonce) {
    std::lock_guard lock(mMutex);
    std::erase_if(mConnections, [&](auto const& entry) { return entry.mClient == &client && entry.mNonce == nonce; });
}

void ClientInteractSwingSession::receive(
    NetworkIdentifier const&         source,
    NetEventCallback&                callback,
    InteractSwingResultPacket const& result
) {
    if (!result.isValid() || result.mSenderSubId != SubClientId::Server) return;
    IClientInstance* client = nullptr;
    {
        std::lock_guard lock(mMutex);
        if (!mEnabled) return;

        auto const found = std::find_if(mConnections.begin(), mConnections.end(), [&](auto const& entry) {
            return entry.mCallback == &callback && entry.mServer == source && entry.mNonce == result.mNonce
                && entry.mReady;
        });

        if (found == mConnections.end()) return;
        client = found->mClient;
    }

    // Game calls can re-enter networking. Revalidate the session/world when
    // claiming the actor sequence, and never hold a session lock during swing.
    if (result.mRequestId != 0) {
        auto pending = prediction(*client);
        if (pending) pending->receive(result);
    } else {
        ClientInteractSwingBehavior::receive(*client, result);
    }
}

bool ClientInteractSwingSession::acceptResult(
    IClientInstance const&           client,
    ILevel const&                    level,
    Mob&                             actor,
    InteractSwingResultPacket const& result
) {
    std::lock_guard lock(mMutex);
    if (!mEnabled) return false;

    auto const found = std::find_if(mConnections.begin(), mConnections.end(), [&](auto const& entry) {
        return entry.mClient == &client && entry.mNonce == result.mNonce && entry.mReady;
    });
    if (found == mConnections.end() || (found->mLevel && found->mLevel != &level)) return false;

    auto& sequences = found->mSequences;
    auto  previous  = sequences.find(result.mActorId);
    if (previous != sequences.end() && result.mSequence <= previous->second.mValue) return false;
    if (previous == sequences.end() && sequences.size() >= 4096) {
        std::erase_if(sequences, [](auto const& entry) { return !entry.second.mOwner.tryUnwrap(); });
        if (sequences.size() >= 4096) return false;
    }

    found->mLevel = &level;

    sequences.insert_or_assign(result.mActorId, Sequence{actor.getEntityContext().getWeakRef(), result.mSequence});
    return true;
}

} // namespace companion
