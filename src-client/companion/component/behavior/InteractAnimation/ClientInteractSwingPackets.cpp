#include "companion/component/behavior/InteractAnimation/ClientInteractSwingSession.h"
#include "companion/component/behavior/InteractAnimation/InteractSwingPackets.h"

namespace companion {

namespace {

class ClientInteractSwingWelcomeHandler final
: public ll::network::PacketHandlerBase<ClientInteractSwingWelcomeHandler, InteractSwingWelcomePacket> {
public:
    void handlePacket(
        NetworkIdentifier const&          source,
        NetEventCallback&                 callback,
        InteractSwingWelcomePacket const& welcome
    ) const {
        ClientInteractSwingSession::getInstance().receive(source, callback, welcome);
    }
};

class ClientInteractSwingResultHandler final
: public ll::network::PacketHandlerBase<ClientInteractSwingResultHandler, InteractSwingResultPacket> {
public:
    void handlePacket(
        NetworkIdentifier const&         source,
        NetEventCallback&                callback,
        InteractSwingResultPacket const& result
    ) const {
        ClientInteractSwingSession::getInstance().receive(source, callback, result);
    }
};

} // namespace

} // namespace companion
