#pragma once

#include <ll/api/Expected.h>
#include <mc/deps/shared_types/legacy/LevelSoundEvent.h>

class Player;
class Vec3;
struct SoundEventIdentifier;

namespace companion {

ll::Expected<> registerPredictiveSoundHook();
void           unregisterPredictiveSoundHook();
void           playPredictiveSound(Player& player, SharedTypes::Legacy::LevelSoundEvent sound, Vec3 const& position);
void           playPredictiveSound(Player& player, ::SoundEventIdentifier const& sound, Vec3 const& position);

} // namespace companion
