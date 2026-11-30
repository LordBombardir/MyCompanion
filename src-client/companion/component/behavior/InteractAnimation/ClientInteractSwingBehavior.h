#pragma once

#include <cstdint>

class IClientInstance;

namespace companion {

class InteractSwingResultPacket;

class ClientInteractSwingBehavior final {
public:
    static void receive(IClientInstance& client, std::uint64_t generation, InteractSwingResultPacket const& result);
};

} // namespace companion
