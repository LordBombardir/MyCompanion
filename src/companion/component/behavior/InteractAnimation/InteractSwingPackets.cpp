#include "companion/component/behavior/InteractAnimation/InteractSwingPackets.h"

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

bool isSource(unsigned source) noexcept {
    return source == static_cast<unsigned>(ActorSwingSource::Build)
        || source == static_cast<unsigned>(ActorSwingSource::Interact)
        || source == static_cast<unsigned>(ActorSwingSource::UseItem)
        || source == static_cast<unsigned>(ActorSwingSource::ThrowItem);
}

bool isHand(unsigned hand) noexcept {
    return hand == static_cast<unsigned>(HandSlot::Mainhand) || hand == static_cast<unsigned>(HandSlot::Offhand);
}

Bedrock::Result<Handshake> readHandshake(ReadOnlyBinaryStream& stream) {
    auto version = stream.getUnsignedVarInt();
    if (!version) return nonstd::make_unexpected(version.error());

    auto nonce = stream.getUnsignedVarInt64();
    if (!nonce) return nonstd::make_unexpected(nonce.error());

    if (*version == 0 || *nonce == 0) {
        return nonstd::make_unexpected(Bedrock::ErrorInfo<>(std::make_error_code(std::errc::bad_message)));
    }

    return Handshake{*version, *nonce};
}

} // namespace

void InteractSwingHelloPacket::write(BinaryStream& stream) const {
    stream.writeUnsignedVarInt(mVersion, nullptr, nullptr);
    stream.writeUnsignedVarInt64(mNonce, nullptr, nullptr);
}

Bedrock::Result<void> InteractSwingHelloPacket::read(ReadOnlyBinaryStream& stream) {
    auto handshake = readHandshake(stream);
    if (!handshake) return nonstd::make_unexpected(handshake.error());

    mVersion = handshake->mVersion;
    mNonce   = handshake->mNonce;
    return {};
}

void InteractSwingWelcomePacket::write(BinaryStream& stream) const {
    stream.writeUnsignedVarInt(mVersion, nullptr, nullptr);
    stream.writeUnsignedVarInt64(mNonce, nullptr, nullptr);
}

Bedrock::Result<void> InteractSwingWelcomePacket::read(ReadOnlyBinaryStream& stream) {
    auto handshake = readHandshake(stream);
    if (!handshake) return nonstd::make_unexpected(handshake.error());

    mVersion = handshake->mVersion;
    mNonce   = handshake->mNonce;
    return {};
}

bool InteractSwingRequestPacket::isValid() const noexcept {
    return mNonce != 0 && mRequestId != 0 && isSource(static_cast<unsigned>(mSource))
        && isHand(static_cast<unsigned>(mHand));
}

void InteractSwingRequestPacket::write(BinaryStream& stream) const {
    stream.writeUnsignedVarInt64(mNonce, nullptr, nullptr);
    stream.writeUnsignedVarInt64(mRequestId, nullptr, nullptr);
    stream.writeUnsignedVarInt(static_cast<unsigned>(mSource), nullptr, nullptr);
    stream.writeUnsignedVarInt(static_cast<unsigned>(mHand), nullptr, nullptr);
}

Bedrock::Result<void> InteractSwingRequestPacket::read(ReadOnlyBinaryStream& stream) {
    auto nonce = stream.getUnsignedVarInt64();
    if (!nonce) return nonstd::make_unexpected(nonce.error());

    auto request = stream.getUnsignedVarInt64();
    if (!request) return nonstd::make_unexpected(request.error());

    auto source = stream.getUnsignedVarInt();
    if (!source) return nonstd::make_unexpected(source.error());

    auto hand = stream.getUnsignedVarInt();
    if (!hand) return nonstd::make_unexpected(hand.error());

    // Validate wide wire values before casting the byte-sized SDK enumerations.
    if (*nonce == 0 || *request == 0 || !isSource(*source) || !isHand(*hand)) return badMessage();

    mNonce     = *nonce;
    mRequestId = *request;
    mSource    = static_cast<ActorSwingSource>(*source);
    mHand      = static_cast<HandSlot>(*hand);
    return {};
}

bool InteractSwingResultPacket::isValid() const noexcept {
    return mNonce != 0 && mSequence != 0 && mActorId != 0 && (mAccepted || mRequestId != 0)
        && isSource(static_cast<unsigned>(mSource)) && isHand(static_cast<unsigned>(mHand))
        && (!mState || (mAccepted && mState->isReplicable() && mState->mHand == mHand));
}

void InteractSwingResultPacket::write(BinaryStream& stream) const {
    stream.writeUnsignedVarInt64(mNonce, nullptr, nullptr);
    stream.writeUnsignedVarInt64(mRequestId, nullptr, nullptr);
    stream.writeUnsignedVarInt64(mSequence, nullptr, nullptr);
    stream.writeUnsignedVarInt64(mActorId, nullptr, nullptr);
    stream.writeUnsignedVarInt(static_cast<unsigned>(mSource), nullptr, nullptr);
    stream.writeUnsignedVarInt(static_cast<unsigned>(mHand), nullptr, nullptr);
    stream.writeUnsignedVarInt(mAccepted ? 1 : 0, nullptr, nullptr);
    stream.writeUnsignedVarInt(mState ? 1 : 0, nullptr, nullptr);
    if (mState) {
        stream.writeUnsignedVarInt(static_cast<unsigned>(mState->mAnimation.mType), nullptr, nullptr);
        stream.writeUnsignedVarInt(static_cast<unsigned>(mState->mAnimation.mDuration), nullptr, nullptr);
        stream.writeUnsignedVarInt(static_cast<unsigned>(mState->mModifiedDuration), nullptr, nullptr);
    }
}

Bedrock::Result<void> InteractSwingResultPacket::read(ReadOnlyBinaryStream& stream) {
    auto nonce = stream.getUnsignedVarInt64();
    if (!nonce) return nonstd::make_unexpected(nonce.error());

    auto request = stream.getUnsignedVarInt64();
    if (!request) return nonstd::make_unexpected(request.error());

    auto sequence = stream.getUnsignedVarInt64();
    if (!sequence) return nonstd::make_unexpected(sequence.error());

    auto actor = stream.getUnsignedVarInt64();
    if (!actor) return nonstd::make_unexpected(actor.error());

    auto source = stream.getUnsignedVarInt();
    if (!source) return nonstd::make_unexpected(source.error());

    auto hand = stream.getUnsignedVarInt();
    if (!hand) return nonstd::make_unexpected(hand.error());

    auto accepted = stream.getUnsignedVarInt();
    if (!accepted) return nonstd::make_unexpected(accepted.error());

    auto hasState = stream.getUnsignedVarInt();
    if (!hasState) return nonstd::make_unexpected(hasState.error());

    if (*nonce == 0 || *sequence == 0 || *actor == 0 || !isSource(*source) || !isHand(*hand) || *accepted > 1
        || *hasState > 1 || (*accepted == 0 && (*request == 0 || *hasState != 0))) {
        return badMessage();
    }

    std::optional<InteractSwingState> state;
    if (*hasState) {
        auto type = stream.getUnsignedVarInt();
        if (!type) return nonstd::make_unexpected(type.error());

        auto duration = stream.getUnsignedVarInt();
        if (!duration) return nonstd::make_unexpected(duration.error());

        auto modified = stream.getUnsignedVarInt();
        if (!modified) return nonstd::make_unexpected(modified.error());

        if ((*type != static_cast<unsigned>(InteractAnimationType::Whack)
             && *type != static_cast<unsigned>(InteractAnimationType::Stab))
            || *duration == 0 || *duration > static_cast<unsigned>(std::numeric_limits<int>::max()) || *modified == 0
            || *modified > static_cast<unsigned>(std::numeric_limits<int>::max())) {
            return badMessage();
        }

        state = InteractSwingState{
            {static_cast<InteractAnimationType>(*type), static_cast<int>(*duration)},
            static_cast<HandSlot>(*hand),
            static_cast<int>(*modified)
        };
    }

    mNonce     = *nonce;
    mRequestId = *request;
    mSequence  = *sequence;
    mActorId   = *actor;
    mSource    = static_cast<ActorSwingSource>(*source);
    mHand      = static_cast<HandSlot>(*hand);
    mAccepted  = *accepted != 0;
    mState     = state;
    return {};
}

} // namespace companion
