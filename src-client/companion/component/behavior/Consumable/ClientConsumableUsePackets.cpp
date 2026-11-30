#include "companion/component/behavior/Consumable/ClientConsumableUseSession.h"
#include "companion/component/behavior/Consumable/ConsumableUsePackets.h"

namespace companion {
namespace {

class ClientConsumableUseStateHandler final
: public ll::network::PacketHandlerBase<ClientConsumableUseStateHandler, ConsumableUseStatePacket> {
public:
    void handlePacket(
        NetworkIdentifier const& source,
        NetEventCallback&        callback,
        ll::network::PacketSide,
        ConsumableUseStatePacket const& packet
    ) const {
        ClientConsumableUseSession::getInstance().receive(source, callback, packet);
    }
};

} // namespace
} // namespace companion
