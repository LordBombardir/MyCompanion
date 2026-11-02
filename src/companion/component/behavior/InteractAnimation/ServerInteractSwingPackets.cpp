#include "companion/component/behavior/InteractAnimation/InteractSwingPackets.h"
#include "companion/component/behavior/InteractAnimation/ServerInteractSwingBehavior.h"
#include "companion/component/behavior/InteractAnimation/ServerInteractSwingBroadcast.h"
#include "companion/component/behavior/InteractAnimation/ServerInteractSwingSession.h"

#include <ll/api/service/Bedrock.h>
#include <mc/network/ServerNetworkHandler.h>
#include <mc/server/ServerPlayer.h>

namespace companion {

namespace {

class ServerInteractSwingHelloHandler final
: public ll::network::PacketHandlerBase<ServerInteractSwingHelloHandler, InteractSwingHelloPacket> {
public:
    void handlePacket(
        NetworkIdentifier const&        source,
        NetEventCallback&               callback,
        InteractSwingHelloPacket const& hello
    ) const {
        auto server = ll::service::getServerNetworkHandler();
        if (!server || static_cast<NetEventCallback*>(&*server) != &callback) return;

        auto* player = server->_getServerPlayer(source, hello.mSenderSubId);
        if (!player) return;

        auto welcome = ServerInteractSwingSession::getInstance().accept(*player, hello);
        if (welcome) welcome->sendTo(*player);
    }
};

class ServerInteractSwingRequestHandler final
: public ll::network::PacketHandlerBase<ServerInteractSwingRequestHandler, InteractSwingRequestPacket> {
public:
    void handlePacket(
        NetworkIdentifier const&          source,
        NetEventCallback&                 callback,
        InteractSwingRequestPacket const& request
    ) const {
        auto server = ll::service::getServerNetworkHandler();
        if (!server || static_cast<NetEventCallback*>(&*server) != &callback) return;

        auto* player = server->_getServerPlayer(source, request.mSenderSubId);
        if (!player) return;

        auto result = ServerInteractSwingBehavior::request(*player, request);
        if (result) ServerInteractSwingBroadcast::send(*player, *result);
    }
};

} // namespace

} // namespace companion
