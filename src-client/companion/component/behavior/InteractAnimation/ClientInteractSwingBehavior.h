#pragma once

class IClientInstance;

namespace companion {

class InteractSwingResultPacket;

class ClientInteractSwingBehavior final {
public:
    static void receive(IClientInstance& client, InteractSwingResultPacket const& result);
};

} // namespace companion
