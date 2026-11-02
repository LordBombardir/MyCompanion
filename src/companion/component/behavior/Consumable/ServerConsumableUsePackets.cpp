#include "companion/component/behavior/Consumable/ServerConsumableUseSession.h"

#include <ll/api/service/Bedrock.h>
#include <mc/network/ServerNetworkHandler.h>
#include <mc/server/ServerPlayer.h>

namespace companion {
namespace {

class ServerConsumableUseHelloHandler final
: public ll::network::PacketHandlerBase<ServerConsumableUseHelloHandler, ConsumableUseHelloPacket> {
public:
    void handlePacket(
        NetworkIdentifier const&        source,
        NetEventCallback&               callback,
        ConsumableUseHelloPacket const& hello
    ) const {
        auto server = ll::service::getServerNetworkHandler();
        if (!server || static_cast<NetEventCallback*>(&*server) != &callback) return;

        auto* player = server->_getServerPlayer(source, hello.mSenderSubId);
        if (!player) return;

        auto welcome = ServerConsumableUseSession::getInstance().accept(*player, hello);
        if (welcome) welcome->sendTo(*player);
    }
};

} // namespace
} // namespace companion
