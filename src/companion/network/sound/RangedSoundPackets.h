#pragma once

// PacketRegistrar requires optional_ref before Packet.h.
// clang-format off
#include <mc/deps/core/utility/optional_ref.h>
#include <ll/api/network/packet/Packet.h>
// clang-format on

#include <ll/api/Expected.h>

namespace companion {

inline constexpr std::uint32_t kRangedSoundProtocolVersion = 1;

// A client offers capability only. It cannot request sound playback on a server.
class RangedSoundHelloPacket final : public ll::network::PacketBase<RangedSoundHelloPacket> {
public:
    std::uint32_t mVersion = kRangedSoundProtocolVersion;
    std::uint64_t mNonce   = 0;

    void                  write(BinaryStream& stream) const override;
    Bedrock::Result<void> read(ReadOnlyBinaryStream& stream) override;
};

// The body is a native, manually serialized LevelSoundEventPacket. Keeping its
// actor identifier/id/baby flag preserves resource-pack entity sound selection.
class RangedSoundPacket final : public ll::network::PacketBase<RangedSoundPacket> {
public:
    std::uint64_t mNonce     = 0;
    std::uint64_t mSequence  = 0;
    int           mDimension = 0;
    float         mRange     = 0;
    std::string   mNativeBody;

    [[nodiscard]] bool    isValid() const noexcept;
    void                  write(BinaryStream& stream) const override;
    Bedrock::Result<void> read(ReadOnlyBinaryStream& stream) override;
};

ll::Expected<> enableRangedSoundNetwork();
void           disableRangedSoundNetwork();

} // namespace companion
