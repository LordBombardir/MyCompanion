#pragma once

#include <ll/api/Expected.h>

class Player;

namespace companion {

ll::Expected<> ensureServerProfileStore();

void notifyProfileRevisionChanged();
void removeProfileSubscriber(Player const& player);
void clearProfileSubscribers();

} // namespace companion
