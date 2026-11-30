#pragma once

#include "companion/profile/ProfileTransfer.h"

// LL's PacketRegistrar uses optional_ref without including its definition.
// Keep this dependency before Packet.h even when includes are sorted.
// clang-format off
#include <mc/deps/core/utility/optional_ref.h>
#include <ll/api/network/packet/Packet.h>
// clang-format on

namespace companion {

// Only a profile specification travels client -> server. Clients cannot upload
// image records through this protocol.
class ProfileRequestPacket final : public ll::network::PacketBase<ProfileRequestPacket> {
public:
    static constexpr std::string_view CustomPacketId{"mycompanion:profile_request"};
    static constexpr uint             PacketVersion{1};
    static constexpr auto             Side = ll::network::PacketSide::Server;
    static constexpr bool             Optional{true};

    static constexpr size_t kMaxProfileBytes = 1024 * 1024;

    uint64_t    mRequestId = 0;
    std::string mProfile;

    void write(BinaryStream& stream) const override;

    Bedrock::Result<void> read(ReadOnlyBinaryStream& stream) override;
};

class ProfileResponsePacket final : public ll::network::PacketBase<ProfileResponsePacket> {
public:
    static constexpr std::string_view CustomPacketId{"mycompanion:profile_response"};
    static constexpr uint             PacketVersion{1};
    static constexpr auto             Side = ll::network::PacketSide::Client;
    static constexpr bool             Optional{true};

    static constexpr uint32_t kChunkBytes = ProfileTransfer::kChunkBytes;
    static constexpr uint32_t kMaxBytes   = ProfileTransfer::kMaxBytes;

    // Request zero is a server invalidation notification, with no image data.
    uint64_t    mRequestId  = 0;
    uint64_t    mRevision   = 0;
    uint32_t    mTotalBytes = 0;
    uint32_t    mOffset     = 0;
    std::string mData;

    void write(BinaryStream& stream) const override;

    Bedrock::Result<void> read(ReadOnlyBinaryStream& stream) override;
};

} // namespace companion
