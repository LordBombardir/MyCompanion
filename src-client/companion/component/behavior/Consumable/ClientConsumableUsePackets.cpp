#include "companion/component/behavior/Consumable/ClientConsumableUseSession.h"
#include "companion/component/behavior/Consumable/ConsumableUsePackets.h"

namespace companion {
namespace {

class ClientConsumableUseWelcomeHandler final
: public ll::network::PacketHandlerBase<ClientConsumableUseWelcomeHandler, ConsumableUseWelcomePacket> {
public:
    void handlePacket(
        NetworkIdentifier const&          source,
        NetEventCallback&                 callback,
        ConsumableUseWelcomePacket const& packet
    ) const {
        ClientConsumableUseSession::getInstance().receive(source, callback, packet);
    }
};

class ClientConsumableUseStateHandler final
: public ll::network::PacketHandlerBase<ClientConsumableUseStateHandler, ConsumableUseStatePacket> {
public:
    void handlePacket(
        NetworkIdentifier const&        source,
        NetEventCallback&               callback,
        ConsumableUseStatePacket const& packet
    ) const {
        ClientConsumableUseSession::getInstance().receive(source, callback, packet);
    }
};

} // namespace
} // namespace companion
