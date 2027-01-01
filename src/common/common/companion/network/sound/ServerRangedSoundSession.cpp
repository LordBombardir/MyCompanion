#include "companion/network/sound/ServerRangedSoundSession.h"

#ifdef LL_PLAT_C
#include "companion/network/sound/ClientRangedSoundSession.h"
#endif

#include <mc/deps/core/utility/BinaryStream.h>
#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/network/MinecraftPackets.h>
#include <mc/network/packet/LevelSoundEventPacket.h>
#include <mc/network/packet/PlaySoundPacket.h>
#include <mc/server/ServerPlayer.h>
#include <mc/world/actor/ActorDefinitionIdentifier.h>
#include <mc/world/actor/ActorSoundIdentifier.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/dimension/Dimension.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace companion {

ServerRangedSoundSession& ServerRangedSoundSession::getInstance() {
    static ServerRangedSoundSession session;
    return session;
}

void ServerRangedSoundSession::setEnabled(bool enabled) {
    std::lock_guard lock(mMutex);
    mEnabled = enabled;
}

bool ServerRangedSoundSession::send(ServerPlayer& player, RangedSoundPacket& packet) {
    if (player.isClientSide() || player.mRemoved || !RangedSoundPacket::canSendTo(player)) return false;
    {
        std::lock_guard lock(mMutex);
        if (!mEnabled || mNextSequence == std::numeric_limits<std::uint64_t>::max()) return false;

        packet.mSequence = ++mNextSequence;
    }

    if (!packet.isValid()) return false;

    packet.sendTo(player);
    return true;
}

void ServerRangedSoundSession::play(
    Actor&                               owner,
    SharedTypes::Legacy::LevelSoundEvent event,
    Vec3 const&                          position,
    float                                range
) {
    if (owner.isClientSide() || owner.mRemoved || !std::isfinite(range) || range <= 0 || !std::isfinite(position.x)
        || !std::isfinite(position.y) || !std::isfinite(position.z)
        || static_cast<unsigned>(event) >= static_cast<unsigned>(SharedTypes::Legacy::LevelSoundEvent::Undefined))
        return;

    Vec3 const  sourcePosition(position);
    auto const  ownerRef  = owner.getEntityContext().getWeakRef();
    auto const* level     = &owner.getLevel();
    auto const  dimension = owner.getDimensionId();

    auto native = MinecraftPackets::createPacket(MinecraftPacketIds::LevelSoundEvent);
    if (!native || native->getId() != MinecraftPacketIds::LevelSoundEvent) return;

    auto& sound = static_cast<LevelSoundEventPacket&>(*native);

    ActorSoundIdentifier const       identifier{owner};
    ActorDefinitionIdentifier const& definition = identifier.mIdentifier;
    sound.mActorIdentifier                      = definition.mCanonicalName->getString();
    sound.mActor                                = identifier.mActorId;
    sound.mIsBaby                               = identifier.mIsBaby;
    sound.mSoundEvent->mSound                   = event;
    sound.mPos                                  = sourcePosition;
    sound.mData                                 = -1;
    sound.mIsGlobal                             = false;
    sound.mFireAtPosition                       = std::nullopt;
    sound.setSerializationMode(SerializationMode::ManualOnly);

    RangedSoundPacket packet;
    packet.mRange     = range;
    packet.mDimension = static_cast<int>(dimension);

    BinaryStream encoded;
    sound.write(encoded);
    packet.mNativeBody = std::move(encoded.mBuffer);

    if (packet.mNativeBody.empty() || packet.mNativeBody.size() > 2048) return;

    std::vector<WeakEntityRef> recipients;
    owner.getDimension().forEachPlayer([&](Player& player) {
        recipients.push_back(player.getEntityContext().getWeakRef());
        return true;
    });

    for (auto const& recipient : recipients) {
        auto alive = ownerRef.tryUnwrap();
        if (!alive || &*alive != &owner || owner.mRemoved || &owner.getLevel() != level
            || owner.getDimensionId() != dimension) {
            break;
        }

        auto listener = recipient.tryUnwrap();
        if (!listener || listener->mRemoved || !listener->isPlayer() || listener->isClientSide()
            || &listener->getLevel() != level || listener->getDimensionId() != dimension) {
            continue;
        }

        auto const& target = listener->getPosition();

        double const dx = static_cast<double>(target.x) - sourcePosition.x;
        double const dy = static_cast<double>(target.y) - sourcePosition.y;
        double const dz = static_cast<double>(target.z) - sourcePosition.z;

        double const distance = dx * dx + dy * dy + dz * dz;
        if (!std::isfinite(distance) || distance > static_cast<double>(range) * range) {
            continue;
        }

        auto& player = static_cast<ServerPlayer&>(*listener);
        if (!getInstance().send(player, packet)) {
            sound.sendTo(player);
        }
    }
}

void ServerRangedSoundSession::playResource(Actor& owner, std::string_view name, Vec3 const& position, float range) {
    if (owner.isClientSide() || owner.mRemoved || name.empty() || !std::isfinite(range) || range <= 0) return;

    auto encode = [](float coordinate) -> std::optional<int> {
        double const scaled = static_cast<double>(coordinate) * 8.0;
        if (!std::isfinite(scaled) || scaled < std::numeric_limits<int>::min()
            || scaled > std::numeric_limits<int>::max()) {
            return std::nullopt;
        }

        return static_cast<int>(scaled);
    };

    Vec3 const sourcePosition(position);

    auto const x = encode(sourcePosition.x), y = encode(sourcePosition.y), z = encode(sourcePosition.z);
    if (!x || !y || !z) return;

    if (name.starts_with("minecraft:")) name.remove_prefix(10);
    if (name.empty()) return;

    PlaySoundPacket packet;
    packet.mName                     = std::string(name);
    packet.mPos                      = BlockPos{*x, *y, *z};
    packet.mVolume                   = std::max(range / 16.0f, std::numeric_limits<float>::min());
    packet.mPitch                    = 1;
    packet.mLoopCount                = 0;
    packet.mBypassListenerRangeCheck = true;
    packet.mSerializationMode        = SerializationMode::ManualOnly;

    auto const  ownerRef  = owner.getEntityContext().getWeakRef();
    auto const* level     = &owner.getLevel();
    auto const  dimension = owner.getDimensionId();

    std::vector<WeakEntityRef> recipients;
    owner.getDimension().forEachPlayer([&](Player& player) {
        recipients.push_back(player.getEntityContext().getWeakRef());
        return true;
    });

    for (auto const& recipient : recipients) {
        auto alive = ownerRef.tryUnwrap();
        if (!alive || &*alive != &owner || owner.mRemoved || &owner.getLevel() != level
            || owner.getDimensionId() != dimension) {
            break;
        }

        auto listener = recipient.tryUnwrap();
        if (!listener || listener->mRemoved || !listener->isPlayer() || listener->isClientSide()
            || &listener->getLevel() != level || listener->getDimensionId() != dimension) {
            continue;
        }

        auto const& target = listener->getPosition();

        double const dx = static_cast<double>(target.x) - sourcePosition.x;
        double const dy = static_cast<double>(target.y) - sourcePosition.y;
        double const dz = static_cast<double>(target.z) - sourcePosition.z;

        double const distance = dx * dx + dy * dy + dz * dz;
        if (!std::isfinite(distance) || distance > static_cast<double>(range) * range) {
            continue;
        }

        packet.sendTo(static_cast<ServerPlayer&>(*listener));
    }
}

ll::Expected<> enableRangedSoundNetwork() {
#ifdef LL_PLAT_C
    if (auto result = enableClientRangedSoundNetwork(); !result) return result;
#endif
    ServerRangedSoundSession::getInstance().setEnabled(true);
    return {};
}

void disableRangedSoundNetwork() {
    ServerRangedSoundSession::getInstance().setEnabled(false);
#ifdef LL_PLAT_C
    disableClientRangedSoundNetwork();
#endif
}

} // namespace companion
