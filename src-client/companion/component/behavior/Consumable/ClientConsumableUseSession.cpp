#include "companion/component/behavior/Consumable/ClientConsumableUseSession.h"

#include "companion/component/behavior/Consumable/ConsumableUsePackets.h"
#include "companion/component/types/ConsumableComponent.h"
#include "companion/runtime/context/RenderItemContext.h"

#include <mc/client/game/IClientInstance.h>
#include <mc/client/multiplayer/ClientLevel.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/legacy/ActorRuntimeID.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/Tick.h>

#include <algorithm>
#include <limits>

namespace companion {

ClientConsumableUseSession& ClientConsumableUseSession::getInstance() {
    static ClientConsumableUseSession session;
    return session;
}

void ClientConsumableUseSession::setEnabled(bool enabled) {
    std::lock_guard lock(mMutex);
    if (mEnabled == enabled) return;

    mEnabled = enabled;
    mConnections.clear();
}

void ClientConsumableUseSession::beginConnection(
    NetworkIdentifier const& source,
    NetEventCallback&        callback,
    IClientInstance&         client
) {
    auto const    sub   = client.getClientSubId();
    ILevel const* level = client.getLevel();

    ConsumableUseHelloPacket hello;
    {
        std::lock_guard lock(mMutex);
        std::erase_if(mConnections, [&](auto const& entry) {
            return entry.mCallback == &callback || entry.mClient == &client;
        });

        if (!mEnabled || static_cast<unsigned>(sub) > 3 || mConnections.size() >= 4
            || mNextNonce == std::numeric_limits<std::uint64_t>::max())
            return;

        hello.mSenderSubId = sub;
        hello.mNonce       = ++mNextNonce;
        mConnections.push_back({source, &callback, &client, sub, hello.mNonce, false, level, 0, {}});
    }

    // Local delivery may synchronously deliver Welcome. Publish first, send
    // without the mutex, and remove only this generation if sending fails.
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

void ClientConsumableUseSession::endConnection(NetEventCallback& callback) {
    std::lock_guard lock(mMutex);
    std::erase_if(mConnections, [&](auto const& entry) { return entry.mCallback == &callback; });
}

void ClientConsumableUseSession::receive(
    NetworkIdentifier const&          source,
    NetEventCallback&                 callback,
    ConsumableUseWelcomePacket const& packet
) {
    if (packet.mVersion != kConsumableUseProtocolVersion || packet.mNonce == 0
        || packet.mSenderSubId != SubClientId::Server)
        return;

    std::lock_guard lock(mMutex);
    if (!mEnabled) return;

    for (auto& connection : mConnections) {
        if (connection.mCallback == &callback && connection.mServer == source && connection.mNonce == packet.mNonce) {
            connection.mReady = true;
            return;
        }
    }
}

void ClientConsumableUseSession::receive(
    NetworkIdentifier const&        source,
    NetEventCallback&               callback,
    ConsumableUseStatePacket const& packet
) {
    if (!packet.isValid() || packet.mSenderSubId != SubClientId::Server) return;

    auto newer = [&](Connection const& connection) {
        auto found = connection.mPoses.find(packet.mActorId);
        return packet.mSequence
             > (found == connection.mPoses.end() ? connection.mRetiredSequence : found->second.mSequence);
    };

    IClientInstance* client = nullptr;

    SubClientId sub = SubClientId::PrimaryClient;
    {
        std::lock_guard lock(mMutex);
        if (!mEnabled) return;

        for (auto const& entry : mConnections) {
            if (entry.mCallback == &callback && entry.mServer == source && entry.mNonce == packet.mNonce && entry.mReady
                && newer(entry)) {
                client = entry.mClient;
                sub    = entry.mSubId;
                break;
            }
        }
    }

    if (!client || client->getClientSubId() != sub) return;

    auto* level = client->getLevel();
    auto* local = client->getLocalPlayer();
    if (!level || !level->isClientSide() || !local || local->mRemoved || &local->getLevel() != level) return;

    auto* actor = level->getRuntimeEntity(ActorRuntimeID{packet.mActorId}, false);
    if (!actor || actor == local || actor->mRemoved || !actor->isPlayer() || actor->isLocalPlayer()
        || !actor->isClientSide() || &actor->getLevel() != level
        || actor->getDimensionId() != local->getDimensionId()) {
        return;
    }

    auto const  owner     = actor->getEntityContext().getWeakRef();
    auto const* dimension = &actor->getDimension();
    auto const  tick      = level->getCurrentTick().tickID;

    std::shared_ptr<ItemStack const> item;
    if (packet.mState) {
        auto const& held   = static_cast<Player const&>(*actor).getCarriedItem();
        auto const  config = ConsumableComponent::get(held);
        if (held.isNull() || !config || config->nativeAnimation() != packet.mState->mAnimation
            || config->durationTicks() != packet.mState->mDuration) {
            return;
        }

        item = std::make_shared<ItemStack>(held);
    }

    auto alive = owner.tryUnwrap();
    if (!alive || &*alive != actor || actor->mRemoved || &actor->getLevel() != level
        || &actor->getDimension() != dimension || actor->getRuntimeID() != ActorRuntimeID{packet.mActorId}
        || client->getLevel() != level) {
        return;
    }

    std::lock_guard lock(mMutex);
    if (!mEnabled) return;

    for (auto& connection : mConnections) {
        if (connection.mClient != client || connection.mSubId != sub || connection.mCallback != &callback
            || connection.mServer != source || connection.mNonce != packet.mNonce || !connection.mReady
            || !newer(connection) || (connection.mLevel && connection.mLevel != level)) {
            continue;
        }

        if (!connection.mPoses.contains(packet.mActorId) && connection.mPoses.size() >= 4096) {
            std::erase_if(connection.mPoses, [&](auto const& entry) {
                bool const stale =
                    !entry.second.mOwner.tryUnwrap() || tick < entry.second.mTick || tick - entry.second.mTick > 40;
                if (stale) {
                    connection.mRetiredSequence = std::max(connection.mRetiredSequence, entry.second.mSequence);
                }

                return stale;
            });

            if (connection.mPoses.size() >= 4096 || !newer(connection)) return;
        }

        connection.mPoses.insert_or_assign(
            packet.mActorId,
            Pose{owner, dimension, std::move(item), packet.mState, tick, packet.mSequence}
        );
        connection.mLevel = level;
        // Order each actor independently: another actor's newer broadcast must
        // not discard this actor's cancellation. A separate watermark rejects
        // old first packets for entries reclaimed by bounded-cache cleanup.
        return;
    }
}

std::optional<ConsumableUseState>
ClientConsumableUseSession::state(Player const& player, ItemStackBase const* rendered) {
    rendered = RenderItemContext::original(rendered);
    if (!player.isClientSide() || player.isLocalPlayer() || player.mRemoved || !player.isAlive()) return std::nullopt;

    auto const* level   = &player.getLevel();
    auto const  actorId = static_cast<std::uint64_t>(player.getRuntimeID());
    auto const  tick    = level->getCurrentTick().tickID;

    struct Candidate {
        IClientInstance* mClient;
        SubClientId      mSubId;
        std::uint64_t    mNonce;
        Pose             mPose;
    };

    std::vector<Candidate> candidates;
    {
        std::lock_guard lock(mMutex);
        if (!mEnabled) return std::nullopt;

        for (auto const& connection : mConnections) {
            if (!connection.mReady || connection.mLevel != level) continue;

            auto found = connection.mPoses.find(actorId);
            if (found != connection.mPoses.end()) {
                candidates.push_back({connection.mClient, connection.mSubId, connection.mNonce, found->second});
            }
        }
    }

    for (auto const& candidate : candidates) {
        auto const& pose = candidate.mPose;

        auto owner = pose.mOwner.tryUnwrap();
        if (!owner || &*owner != &player || !pose.mState || !pose.mItem || tick < pose.mTick || tick - pose.mTick > 40
            || &player.getDimension() != pose.mDimension || candidate.mClient->getLevel() != level
            || candidate.mClient->getClientSubId() != candidate.mSubId) {
            continue;
        }

        auto const& held = player.getCarriedItem();
        if (held.isNull() || !pose.mItem->matchesItem(held) || !pose.mItem->hasSameUserData(held)
            || (rendered
                && (rendered->isNull() || !pose.mItem->matchesItem(*rendered)
                    || !pose.mItem->hasSameUserData(*rendered)))) {
            continue;
        }

        auto state = pose.mState->advanced(tick - pose.mTick);
        if (!state) continue;

        std::lock_guard lock(mMutex);
        if (!mEnabled) return std::nullopt;

        for (auto const& connection : mConnections) {
            if (!connection.mReady || connection.mClient != candidate.mClient || connection.mNonce != candidate.mNonce
                || connection.mLevel != level) {
                continue;
            }

            auto current = connection.mPoses.find(actorId);
            if (current != connection.mPoses.end() && current->second.mSequence == pose.mSequence) {
                return state;
            }
        }
    }

    return std::nullopt;
}

} // namespace companion
