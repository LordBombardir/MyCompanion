#pragma once

class LocalPlayer;
class MinecraftScreenModel;

namespace companion {

[[nodiscard]] LocalPlayer* getScreenLocalPlayer(MinecraftScreenModel const& model);

} // namespace companion
