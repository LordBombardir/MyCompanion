#include "companion/network/sound/ClientRangedSoundSession.h"

#include "companion/network/sound/RangedSoundPackets.h"

#include <ll/api/memory/Hook.h>
#include <mc/client/game/IClientInstance.h>
#include <mc/client/multiplayer/ClientLevel.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/client/renderer/game/LevelRendererPlayer.h>
#include <mc/deps/audio/ServerSoundHandle.h>
#include <mc/deps/core/utility/ReadOnlyBinaryStream.h>
#include <mc/network/MinecraftPackets.h>
#include <mc/network/NetEventCallback.h>
#include <mc/network/packet/LevelSoundEventPacket.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace companion {
namespace {

// Scoped to native decoding/dispatch of one authenticated server sound. No
// resource definitions or global audio settings are changed.
struct Playback {
    IClientInstance* mClient;
    Vec3             mPosition;
    float            mRange;
    Playback*        mPrevious;

    static thread_local Playback* sCurrent;

    Playback(IClientInstance& client, Vec3 const& position, float range)
    : mClient(&client),
      mPosition(position),
      mRange(range),
      mPrevious(sCurrent) {
        sCurrent = this;
    }

    ~Playback() { sCurrent = mPrevious; }

    bool matchesPosition(Vec3 const& position) const {
        return position.x == mPosition.x && position.y == mPosition.y && position.z == mPosition.z;
    }

    bool matchesClient(LevelRendererPlayer const& renderer) const {
        return &static_cast<IClientInstance&>(renderer.mClientInstance) == mClient;
    }
};

thread_local Playback* Playback::sCurrent = nullptr;

class SuspendPlayback final {
public:
    SuspendPlayback() : mPrevious(std::exchange(Playback::sCurrent, nullptr)) {}
    ~SuspendPlayback() { Playback::sCurrent = mPrevious; }

private:
    Playback* mPrevious;
};

bool insideRange(Vec3 const& listener, Vec3 const& position, float range) {
    double const dx = static_cast<double>(listener.x) - position.x;
    double const dy = static_cast<double>(listener.y) - position.y;
    double const dz = static_cast<double>(listener.z) - position.z;

    double const distance = dx * dx + dy * dy + dz * dz;
    return std::isfinite(distance) && distance <= static_cast<double>(range) * range;
}

// The renderer performs its own distance check before reaching SoundEngine.
// Adjust here, retaining native pitch, subtitles and spatial source position.
LL_AUTO_TYPE_INSTANCE_HOOK(
    RangedLevelSoundHook,
    ll::memory::HookPriority::Normal,
    LevelRendererPlayer,
    &LevelRendererPlayer::playSound,
    void,
    std::string const&               name,
    Vec3 const&                      position,
    float                            volume,
    float                            pitch,
    bool                             isLocalPlayer,
    std::optional<ServerSoundHandle> handle
) {
    auto const* playback = Playback::sCurrent;
    if (playback && playback->matchesPosition(position)) {
        // A shared client level can notify several split-screen renderers. Each
        // sub-client receives its own authenticated packet, so dispatch once.
        if (!playback->matchesClient(*this)) return;

        volume = std::max(playback->mRange / 16.0f, std::numeric_limits<float>::min());
    }

    SuspendPlayback suspend;
    origin(name, position, volume, pitch, isLocalPlayer, handle);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    RangedDeferredLevelSoundHook,
    ll::memory::HookPriority::Normal,
    LevelRendererPlayer,
    &LevelRendererPlayer::playDeferredSound,
    void,
    std::string const& name,
    Vec3 const&        position,
    float              volume,
    float              pitch
) {
    auto const* playback = Playback::sCurrent;
    if (playback && playback->matchesPosition(position)) {
        if (!playback->matchesClient(*this)) return;

        volume = std::max(playback->mRange / 16.0f, std::numeric_limits<float>::min());
    }

    // Deferred native playback stores this volume, so the override outlives the
    // dispatch scope without retaining pointers to this packet or connection.
    SuspendPlayback suspend;
    origin(name, position, volume, pitch);
}

class ClientRangedSoundHandler final
: public ll::network::PacketHandlerBase<ClientRangedSoundHandler, RangedSoundPacket> {
public:
    void
    handlePacket(NetworkIdentifier const& source, NetEventCallback& callback, RangedSoundPacket const& packet) const {
        ClientRangedSoundSession::getInstance().receive(source, callback, packet);
    }
};

} // namespace

ClientRangedSoundSession& ClientRangedSoundSession::getInstance() {
    static ClientRangedSoundSession session;
    return session;
}

void ClientRangedSoundSession::setEnabled(bool enabled) {
    std::lock_guard lock(mMutex);
    if (mEnabled == enabled) return;

    mEnabled = enabled;
    mConnections.clear();
}

void ClientRangedSoundSession::beginConnection(
    NetworkIdentifier const& source,
    NetEventCallback&        callback,
    IClientInstance&         client
) {
    auto const    sub   = client.getClientSubId();
    ILevel const* level = client.getLevel();

    RangedSoundHelloPacket hello;
    {
        std::lock_guard lock(mMutex);
        std::erase_if(mConnections, [&](auto const& entry) {
            return entry.mCallback == &callback || entry.mClient == &client;
        });

        if (!mEnabled || static_cast<unsigned>(sub) > 3 || mConnections.size() >= 4
            || mNextNonce == std::numeric_limits<std::uint64_t>::max())
            return;

        hello.mNonce       = ++mNextNonce;
        hello.mSenderSubId = sub;
        mConnections.push_back({source, &callback, &client, level, sub, hello.mNonce});
    }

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

void ClientRangedSoundSession::endConnection(NetEventCallback& callback) {
    std::lock_guard lock(mMutex);
    std::erase_if(mConnections, [&](auto const& entry) { return entry.mCallback == &callback; });
}

void ClientRangedSoundSession::receive(
    NetworkIdentifier const& source,
    NetEventCallback&        callback,
    RangedSoundPacket const& packet
) {
    if (!packet.isValid() || packet.mSenderSubId != SubClientId::Server) return;
    IClientInstance* client = nullptr;

    SubClientId sub = SubClientId::PrimaryClient;
    {
        std::lock_guard lock(mMutex);
        if (!mEnabled) return;
        for (auto const& entry : mConnections) {
            if (entry.mCallback == &callback && entry.mServer == source && entry.mNonce == packet.mNonce
                && packet.mSequence > entry.mSequence) {
                client = entry.mClient;
                sub    = entry.mSubId;
                break;
            }
        }
    }

    if (!client || client->getClientSubId() != sub) return;

    auto* level = client->getLevel();
    auto* local = client->getLocalPlayer();
    if (!level || !level->isClientSide() || !local || local->mRemoved || &local->getLevel() != level
        || static_cast<int>(local->getDimensionId()) != packet.mDimension) {
        return;
    }

    auto const owner = local->getEntityContext().getWeakRef();

    auto native = MinecraftPackets::createPacket(MinecraftPacketIds::LevelSoundEvent);
    if (!native || native->getId() != MinecraftPacketIds::LevelSoundEvent) return;

    auto& sound = static_cast<LevelSoundEventPacket&>(*native);
    sound.setSerializationMode(SerializationMode::ManualOnly);

    ReadOnlyBinaryStream input{packet.mNativeBody, false};
    if (!sound._read(input) || !input.ensureReadCompleted()) return;

    auto const* event = std::get_if<SharedTypes::Legacy::LevelSoundEvent>(&sound.mSoundEvent->mSound.get());
    if (!event
        || static_cast<unsigned>(*event) >= static_cast<unsigned>(SharedTypes::Legacy::LevelSoundEvent::Undefined)
        || sound.mIsGlobal || sound.mFireAtPosition.get()) {
        return;
    }

    Vec3 const position = sound.mPos;
    if (!insideRange(local->getPosition(), position, packet.mRange)) return;

    auto alive = owner.tryUnwrap();
    if (!alive || &*alive != local || local->mRemoved || &local->getLevel() != level || client->getLevel() != level
        || static_cast<int>(local->getDimensionId()) != packet.mDimension) {
        return;
    }

    {
        std::lock_guard lock(mMutex);
        if (!mEnabled) return;

        auto found = std::find_if(mConnections.begin(), mConnections.end(), [&](auto const& entry) {
            return entry.mCallback == &callback && entry.mServer == source && entry.mNonce == packet.mNonce
                && entry.mClient == client && entry.mSubId == sub && (!entry.mLevel || entry.mLevel == level)
                && packet.mSequence > entry.mSequence;
        });

        if (found == mConnections.end()) return;

        found->mLevel    = level;
        found->mSequence = packet.mSequence;
    }

    Playback playback{*client, position, packet.mRange};
    callback.handle(source, sound);
}

} // namespace companion
