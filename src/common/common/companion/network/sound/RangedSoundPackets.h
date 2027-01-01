#pragma once

// PacketRegistrar requires optional_ref before Packet.h.
// clang-format off
#include <mc/deps/core/utility/optional_ref.h>
#include <ll/api/network/packet/Packet.h>
// clang-format on

#include <ll/api/Expected.h>

namespace companion {

// The body is a native, manually serialized LevelSoundEventPacket. Keeping its
// actor identifier/id/baby flag preserves resource-pack entity sound selection.
class RangedSoundPacket final : public ll::network::PacketBase<RangedSoundPacket> {
public:
    static constexpr std::string_view CustomPacketId{"mycompanion:ranged_sound"};
    static constexpr uint             PacketVersion{2};
    static constexpr auto             Side = ll::network::PacketSide::Client;
    static constexpr bool             Optional{true};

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
