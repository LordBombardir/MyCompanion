#pragma once

#include "companion/component/behavior/Consumable/ConsumableUseState.h"

// PacketRegistrar requires optional_ref before Packet.h.
// clang-format off
#include <mc/deps/core/utility/optional_ref.h>
#include <ll/api/network/packet/Packet.h>
// clang-format on

namespace companion {

// Only a server sends these snapshots. An absent pose cancels presentation;
// receiving it never starts item use, changes inventory or runs consume effects.
class ConsumableUseStatePacket final : public ll::network::PacketBase<ConsumableUseStatePacket> {
public:
    static constexpr std::string_view CustomPacketId{"mycompanion:consumable_use_state"};
    static constexpr uint             PacketVersion{2};
    static constexpr auto             Side = ll::network::PacketSide::Client;
    static constexpr bool             Optional{true};

    std::uint64_t                     mSequence = 0;
    std::uint64_t                     mActorId  = 0;
    std::optional<ConsumableUseState> mState;

    [[nodiscard]] bool isValid() const noexcept;

    void                  write(BinaryStream& stream) const override;
    Bedrock::Result<void> read(ReadOnlyBinaryStream& stream) override;
};

} // namespace companion
