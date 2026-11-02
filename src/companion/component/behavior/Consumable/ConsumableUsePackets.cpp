#include "companion/component/behavior/Consumable/ConsumableUsePackets.h"

#include <mc/deps/core/utility/BinaryStream.h>
#include <mc/deps/core/utility/ReadOnlyBinaryStream.h>

#include <limits>
#include <system_error>

namespace companion {
namespace {

struct Handshake {
    std::uint32_t mVersion;
    std::uint64_t mNonce;
};

auto badMessage() {
    return nonstd::make_unexpected(Bedrock::ErrorInfo<>(std::make_error_code(std::errc::bad_message)));
}

Bedrock::Result<Handshake> readHandshake(ReadOnlyBinaryStream& stream) {
    auto version = stream.getUnsignedVarInt();
    if (!version) return nonstd::make_unexpected(version.error());

    auto nonce = stream.getUnsignedVarInt64();
    if (!nonce) return nonstd::make_unexpected(nonce.error());

    // Unknown versions can be decoded, but the session must refuse them.
    if (*version == 0 || *nonce == 0) return badMessage();
    return Handshake{*version, *nonce};
}

} // namespace

void ConsumableUseHelloPacket::write(BinaryStream& stream) const {
    stream.writeUnsignedVarInt(mVersion, nullptr, nullptr);
    stream.writeUnsignedVarInt64(mNonce, nullptr, nullptr);
}

Bedrock::Result<void> ConsumableUseHelloPacket::read(ReadOnlyBinaryStream& stream) {
    auto handshake = readHandshake(stream);
    if (!handshake) return nonstd::make_unexpected(handshake.error());

    mVersion = handshake->mVersion;
    mNonce   = handshake->mNonce;
    return {};
}

void ConsumableUseWelcomePacket::write(BinaryStream& stream) const {
    stream.writeUnsignedVarInt(mVersion, nullptr, nullptr);
    stream.writeUnsignedVarInt64(mNonce, nullptr, nullptr);
}

Bedrock::Result<void> ConsumableUseWelcomePacket::read(ReadOnlyBinaryStream& stream) {
    auto handshake = readHandshake(stream);
    if (!handshake) return nonstd::make_unexpected(handshake.error());

    mVersion = handshake->mVersion;
    mNonce   = handshake->mNonce;
    return {};
}

bool ConsumableUseStatePacket::isValid() const noexcept {
    return mNonce != 0 && mSequence != 0 && mActorId != 0 && (!mState || mState->isValid());
}

void ConsumableUseStatePacket::write(BinaryStream& stream) const {
    stream.writeUnsignedVarInt64(mNonce, nullptr, nullptr);
    stream.writeUnsignedVarInt64(mSequence, nullptr, nullptr);
    stream.writeUnsignedVarInt64(mActorId, nullptr, nullptr);
    stream.writeUnsignedVarInt(mState ? 1 : 0, nullptr, nullptr);
    if (mState) {
        stream.writeUnsignedVarInt(static_cast<unsigned>(mState->mAnimation), nullptr, nullptr);
        stream.writeUnsignedVarInt(static_cast<unsigned>(mState->mDuration), nullptr, nullptr);
        stream.writeUnsignedVarInt(static_cast<unsigned>(mState->mRemaining), nullptr, nullptr);
    }
}

Bedrock::Result<void> ConsumableUseStatePacket::read(ReadOnlyBinaryStream& stream) {
    auto nonce = stream.getUnsignedVarInt64();
    if (!nonce) return nonstd::make_unexpected(nonce.error());

    auto sequence = stream.getUnsignedVarInt64();
    if (!sequence) return nonstd::make_unexpected(sequence.error());

    auto actor = stream.getUnsignedVarInt64();
    if (!actor) return nonstd::make_unexpected(actor.error());

    auto hasState = stream.getUnsignedVarInt();
    if (!hasState) return nonstd::make_unexpected(hasState.error());

    if (*nonce == 0 || *sequence == 0 || *actor == 0 || *hasState > 1) return badMessage();

    std::optional<ConsumableUseState> state;
    if (*hasState) {
        auto animation = stream.getUnsignedVarInt();
        if (!animation) return nonstd::make_unexpected(animation.error());

        auto duration = stream.getUnsignedVarInt();
        if (!duration) return nonstd::make_unexpected(duration.error());

        auto remaining = stream.getUnsignedVarInt();
        if (!remaining) return nonstd::make_unexpected(remaining.error());

        if (!ConsumableUseState::isAnimation(*animation) || *duration == 0
            || *duration > static_cast<unsigned>(std::numeric_limits<int>::max()) || *remaining == 0
            || *remaining > *duration) {
            return badMessage();
        }

        state = ConsumableUseState{
            static_cast<SharedTypes::Legacy::UseAnimation>(*animation),
            static_cast<int>(*duration),
            static_cast<int>(*remaining)
        };
    }

    // Commit only a completely decoded and validated snapshot.
    mNonce    = *nonce;
    mSequence = *sequence;
    mActorId  = *actor;
    mState    = state;
    return {};
}

} // namespace companion
