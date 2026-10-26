#include "companion/profile/ProfilePackets.h"

#include <mc/deps/core/utility/BinaryStream.h>
#include <mc/deps/core/utility/ReadOnlyBinaryStream.h>

namespace companion {

namespace {

Bedrock::Result<void> badPacket() {
    return nonstd::make_unexpected(Bedrock::ErrorInfo<>(std::make_error_code(std::errc::bad_message)));
}

} // namespace

void ProfileRequestPacket::write(BinaryStream& stream) const {
    stream.writeUnsignedVarInt64(mRequestId, nullptr, nullptr);
    stream.writeString(mProfile, nullptr, nullptr);
}

Bedrock::Result<void> ProfileRequestPacket::read(ReadOnlyBinaryStream& stream) {
    auto id = stream.getUnsignedVarInt64();
    if (!id) {
        return nonstd::make_unexpected(id.error());
    }

    auto profile = stream.getString(kMaxProfileBytes);
    if (!profile) {
        return nonstd::make_unexpected(profile.error());
    }

    if (*id == 0 || profile->empty()) {
        return badPacket();
    }

    mRequestId = *id;
    mProfile   = std::move(*profile);
    return {};
}

void ProfileResponsePacket::write(BinaryStream& stream) const {
    stream.writeUnsignedVarInt64(mRequestId, nullptr, nullptr);
    stream.writeUnsignedVarInt64(mRevision, nullptr, nullptr);
    stream.writeUnsignedVarInt(mTotalBytes, nullptr, nullptr);
    stream.writeUnsignedVarInt(mOffset, nullptr, nullptr);
    stream.writeString(mData, nullptr, nullptr);
}

Bedrock::Result<void> ProfileResponsePacket::read(ReadOnlyBinaryStream& stream) {
    auto id = stream.getUnsignedVarInt64();
    if (!id) {
        return nonstd::make_unexpected(id.error());
    }

    auto revision = stream.getUnsignedVarInt64();
    if (!revision) {
        return nonstd::make_unexpected(revision.error());
    }

    auto total = stream.getUnsignedVarInt();
    if (!total) {
        return nonstd::make_unexpected(total.error());
    }

    auto offset = stream.getUnsignedVarInt();
    if (!offset) {
        return nonstd::make_unexpected(offset.error());
    }

    auto data = stream.getString(kChunkBytes);
    if (!data) {
        return nonstd::make_unexpected(data.error());
    }

    if (*total > kMaxBytes || *offset > *total || data->size() > *total - *offset
        || (*id == 0 && (*total != 0 || !data->empty())) || (*id != 0 && data->empty())) {
        return badPacket();
    }

    mRequestId  = *id;
    mRevision   = *revision;
    mTotalBytes = *total;
    mOffset     = *offset;
    mData       = std::move(*data);
    return {};
}

} // namespace companion
