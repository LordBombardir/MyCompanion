#pragma once

class Player;

namespace companion {

class ServerConsumableUseBroadcast final {
public:
    static void tick(Player& player, bool force = false);
};

} // namespace companion
