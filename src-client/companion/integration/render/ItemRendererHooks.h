#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerItemRenderCallHook();
void           unregisterItemRenderCallHook();

ll::Expected<> registerActorShadowHook();
void           unregisterActorShadowHook();

ll::Expected<> registerItemRendererHooks();
void           unregisterItemRendererHooks();

} // namespace companion
