#pragma once

#include <ll/api/Expected.h>

namespace companion {

ll::Expected<> registerAnimationPoseHooks();
void           unregisterAnimationPoseHooks();
ll::Expected<> registerBoneChannelHook();
void           unregisterBoneChannelHook();

} // namespace companion
