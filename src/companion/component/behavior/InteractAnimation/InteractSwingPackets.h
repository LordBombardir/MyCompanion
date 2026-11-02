#pragma once

#include "companion/component/behavior/InteractAnimation/InteractSwingOperation.h"

// PacketRegistrar requires optional_ref before Packet.h.
// clang-format off
#include <mc/deps/core/utility/optional_ref.h>
#include <ll/api/network/packet/Packet.h>
// clang-format on

#include <cstdint>

namespace companion {

inline constexpr std::uint32_t kInteractSwingProtocolVersion = 1;

// Capability negotiation carries no actor, equipment or animation overrides.
// Unknown protocol versions are decoded but never enable the swing channel.
class InteractSwingHelloPacket final : public ll::network::PacketBase<InteractSwingHelloPacket> {
public:
    std::uint32_t mVersion = kInteractSwingProtocolVersion;
    std::uint64_t mNonce   = 0;

    void                  write(BinaryStream& stream) const override;
    Bedrock::Result<void> read(ReadOnlyBinaryStream& stream) override;
};

class InteractSwingWelcomePacket final : public ll::network::PacketBase<InteractSwingWelcomePacket> {
public:
    std::uint32_t mVersion = kInteractSwingProtocolVersion;
    std::uint64_t mNonce   = 0;

    void                  write(BinaryStream& stream) const override;
    Bedrock::Result<void> read(ReadOnlyBinaryStream& stream) override;
};

// A request identifies an operation on the sender's player, never an arbitrary
// actor or client-selected animation/duration. Equipment remains authoritative.
class InteractSwingRequestPacket final : public ll::network::PacketBase<InteractSwingRequestPacket> {
public:
    std::uint64_t    mNonce     = 0;
    std::uint64_t    mRequestId = 0;
    ActorSwingSource mSource    = ActorSwingSource::Interact;
    HandSlot         mHand      = HandSlot::Mainhand;

    [[nodiscard]] bool isValid() const noexcept;

    void                  write(BinaryStream& stream) const override;
    Bedrock::Result<void> read(ReadOnlyBinaryStream& stream) override;
};

class InteractSwingResultPacket final : public ll::network::PacketBase<InteractSwingResultPacket> {
public:
    std::uint64_t                     mNonce     = 0;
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
