#pragma once

#include "companion/component/behavior/InteractAnimation/InteractSwingPackets.h"

class ServerPlayer;
class ServerNetworkHandler;
class AnimatePacket;

namespace companion {

class ServerInteractSwingBehavior final {
public:
    [[nodiscard]] static std::optional<InteractSwingResultPacket>
    request(ServerPlayer& player, InteractSwingRequestPacket const& request);
    [[nodiscard]] static bool
    vanilla(ServerNetworkHandler& server, NetworkIdentifier const& source, AnimatePacket const& packet);
};

} // namespace companion
