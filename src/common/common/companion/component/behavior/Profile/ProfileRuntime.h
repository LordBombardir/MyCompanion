#pragma once

#include <ll/api/Expected.h>

class Player;

namespace companion {

ll::Expected<> enableProfileRuntime();
void           disableProfileRuntime();

bool isProfileRuntimeEnabled();

void cachePlayerProfile(Player const& player);

} // namespace companion
