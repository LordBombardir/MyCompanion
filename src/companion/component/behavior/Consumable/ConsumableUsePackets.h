#pragma once

#include "companion/component/behavior/Consumable/ConsumableUseState.h"

// PacketRegistrar requires optional_ref before Packet.h.
// clang-format off
#include <mc/deps/core/utility/optional_ref.h>
#include <ll/api/network/packet/Packet.h>
// clang-format on

namespace companion {

inline constexpr std::uint32_t kConsumableUseProtocolVersion = 1;

// Capability negotiation carries no actor or consumption override from a client.
class ConsumableUseHelloPacket final : public ll::network::PacketBase<ConsumableUseHelloPacket> {
public:
    std::uint32_t mVersion = kConsumableUseProtocolVersion;
    std::uint64_t mNonce   = 0;

    void                  write(BinaryStream& stream) const override;
    Bedrock::Result<void> read(ReadOnlyBinaryStream& stream) override;
};

class ConsumableUseWelcomePacket final : public ll::network::PacketBase<ConsumableUseWelcomePacket> {
public:
    std::uint32_t mVersion = kConsumableUseProtocolVersion;
    std::uint64_t mNonce   = 0;

    void                  write(BinaryStream& stream) const override;
    Bedrock::Result<void> read(ReadOnlyBinaryStream& stream) override;
};

// Only a server sends these snapshots. An absent pose cancels presentation;
// receiving it never starts item use, changes inventory or runs consume effects.
class ConsumableUseStatePacket final : public ll::network::PacketBase<ConsumableUseStatePacket> {
public:
    std::uint64_t                     mNonce    = 0;
    std::uint64_t                     mSequence = 0;
    std::uint64_t                     mActorId  = 0;
    std::optional<ConsumableUseState> mState;

    [[nodiscard]] bool isValid() const noexcept;

    void                  write(BinaryStream& stream) const override;
    Bedrock::Result<void> read(ReadOnlyBinaryStream& stream) override;
};

} // namespace companion
