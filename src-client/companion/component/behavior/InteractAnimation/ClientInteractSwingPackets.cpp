#include "companion/component/behavior/InteractAnimation/ClientInteractSwingSession.h"
#include "companion/component/behavior/InteractAnimation/InteractSwingPackets.h"

namespace companion {

namespace {

class ClientInteractSwingResultHandler final
: public ll::network::PacketHandlerBase<ClientInteractSwingResultHandler, InteractSwingResultPacket> {
public:
    void handlePacket(
        NetworkIdentifier const& source,
        NetEventCallback&        callback,
        ll::network::PacketSide,
        InteractSwingResultPacket const& result
    ) const {
        ClientInteractSwingSession::getInstance().receive(source, callback, result);
    }
};

} // namespace

} // namespace companion
