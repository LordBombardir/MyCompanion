#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerBlockActorDataHooks();
void           unregisterBlockActorDataHooks();
ll::Expected<> registerBlockPlacementHook();
void           unregisterBlockPlacementHook();

} // namespace companion
