#pragma once

#include "companion/component/behavior/InteractAnimation/InteractSwingOperation.h"
#include <cstdint>

class ServerPlayer;

namespace companion {

class InteractSwingResultPacket;

class ServerInteractSwingBroadcast final {
public:
    static void send(ServerPlayer const& owner, InteractSwingResultPacket const& result);
    static void sendDirect(
        ServerPlayer const&               owner,
        std::uint64_t                     sequence,
        ActorSwingSource                  source,
        HandSlot                          hand,
        std::optional<InteractSwingState> state
    );
};

} // namespace companion
