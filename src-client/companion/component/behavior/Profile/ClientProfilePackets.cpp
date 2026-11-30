#include "companion/component/behavior/Profile/ClientProfileCache.h"
#include "companion/profile/ProfilePackets.h"

namespace companion {

namespace {

class ClientProfileResponseHandler final
: public ll::network::PacketHandlerBase<ClientProfileResponseHandler, ProfileResponsePacket> {
public:
    void handlePacket(
        NetworkIdentifier const& source,
        NetEventCallback&        callback,
        ll::network::PacketSide,
        ProfileResponsePacket const& packet
    ) const {
        ClientProfileCache::getInstance().receive(source, callback, packet);
    }
};

} // namespace

} // namespace companion
