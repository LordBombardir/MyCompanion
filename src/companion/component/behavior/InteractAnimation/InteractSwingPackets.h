#pragma once

#include "companion/component/behavior/InteractAnimation/InteractSwingOperation.h"

// PacketRegistrar requires optional_ref before Packet.h.
// clang-format off
#include <mc/deps/core/utility/optional_ref.h>
#include <ll/api/network/packet/Packet.h>
// clang-format on

#include <cstdint>

namespace companion {

// The authenticated sender's actor ID is checked against this snapshot before
// acting on the request. Equipment, animation and duration remain authoritative.
class InteractSwingRequestPacket final : public ll::network::PacketBase<InteractSwingRequestPacket> {
public:
    static constexpr std::string_view CustomPacketId{"mycompanion:interact_swing_request"};
    static constexpr uint             PacketVersion{2};
    static constexpr auto             Side = ll::network::PacketSide::Server;
    static constexpr bool             Optional{true};

    std::uint64_t    mRequestId = 0;
    std::uint64_t    mActorId   = 0;
    ActorSwingSource mSource    = ActorSwingSource::Interact;
    HandSlot         mHand      = HandSlot::Mainhand;

    [[nodiscard]] bool isValid() const noexcept;

    void                  write(BinaryStream& stream) const override;
    Bedrock::Result<void> read(ReadOnlyBinaryStream& stream) override;
};

class InteractSwingResultPacket final : public ll::network::PacketBase<InteractSwingResultPacket> {
public:
    static constexpr std::string_view CustomPacketId{"mycompanion:interact_swing_result"};
    static constexpr uint             PacketVersion{2};
    static constexpr auto             Side = ll::network::PacketSide::Client;
    static constexpr bool             Optional{true};

    std::uint64_t                     mRequestId = 0;
    std::uint64_t                     mSequence  = 0;
    std::uint64_t                     mActorId   = 0;
    ActorSwingSource                  mSource    = ActorSwingSource::Interact;
    HandSlot                          mHand      = HandSlot::Mainhand;
    bool                              mAccepted  = false;
    std::optional<InteractSwingState> mState;

    [[nodiscard]] bool isValid() const noexcept;

    void                  write(BinaryStream& stream) const override;
    Bedrock::Result<void> read(ReadOnlyBinaryStream& stream) override;
};

} // namespace companion
