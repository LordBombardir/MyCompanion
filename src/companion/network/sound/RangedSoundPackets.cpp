#include "companion/network/sound/RangedSoundPackets.h"

#include <mc/deps/core/utility/BinaryStream.h>
#include <mc/deps/core/utility/ReadOnlyBinaryStream.h>

#include <cmath>
#include <system_error>

namespace companion {
namespace {

auto badMessage() {
    return nonstd::make_unexpected(Bedrock::ErrorInfo<>(std::make_error_code(std::errc::bad_message)));
}

} // namespace

void RangedSoundHelloPacket::write(BinaryStream& stream) const {
    stream.writeUnsignedVarInt(mVersion, nullptr, nullptr);
    stream.writeUnsignedVarInt64(mNonce, nullptr, nullptr);
}

Bedrock::Result<void> RangedSoundHelloPacket::read(ReadOnlyBinaryStream& stream) {
    auto version = stream.getUnsignedVarInt();
    if (!version) return nonstd::make_unexpected(version.error());

    auto nonce = stream.getUnsignedVarInt64();
    if (!nonce) return nonstd::make_unexpected(nonce.error());

    if (*version == 0 || *nonce == 0) return badMessage();

    mVersion = *version;
    mNonce   = *nonce;
    return {};
}

bool RangedSoundPacket::isValid() const noexcept {
    return mNonce != 0 && mSequence != 0 && std::isfinite(mRange) && mRange > 0 && !mNativeBody.empty()
        && mNativeBody.size() <= 2048;
}

void RangedSoundPacket::write(BinaryStream& stream) const {
    stream.writeUnsignedVarInt64(mNonce, nullptr, nullptr);
    stream.writeUnsignedVarInt64(mSequence, nullptr, nullptr);
    stream.writeVarInt(mDimension, nullptr, nullptr);
    stream.writeFloat(mRange, nullptr, nullptr);
    stream.writeString(mNativeBody, nullptr, nullptr);
}

Bedrock::Result<void> RangedSoundPacket::read(ReadOnlyBinaryStream& stream) {
    auto nonce = stream.getUnsignedVarInt64();
    if (!nonce) return nonstd::make_unexpected(nonce.error());

    auto sequence = stream.getUnsignedVarInt64();
    if (!sequence) return nonstd::make_unexpected(sequence.error());

    auto dimension = stream.getVarInt();
    if (!dimension) return nonstd::make_unexpected(dimension.error());

    auto range = stream.getFloat();
    if (!range) return nonstd::make_unexpected(range.error());

    auto body = stream.getString(2048);
    if (!body) return nonstd::make_unexpected(body.error());

    if (*nonce == 0 || *sequence == 0 || !std::isfinite(*range) || *range <= 0 || body->empty()) {
        return badMessage();
    }

    mNonce      = *nonce;
    mSequence   = *sequence;
    mDimension  = *dimension;
    mRange      = *range;
    mNativeBody = std::move(*body);
    return {};
}

} // namespace companion
