#include "companion/component/behavior/JukeboxPlayable/JukeboxPlayableRuntime.h"

#include "companion/patch/JukeboxPlayable/JukeboxReadPatch.h"

#include <atomic>

namespace companion {

namespace {
std::atomic_bool sEnabled{false};
}

ll::Expected<> enableJukeboxPlayableRuntime() {
    if (sEnabled) return {};
    if (auto result = applyJukeboxReadPatch(); !result) return result;

    sEnabled = true;
    return {};
}

void disableJukeboxPlayableRuntime() {
    sEnabled = false;
    restoreJukeboxReadPatch();
}

bool isJukeboxPlayableRuntimeEnabled() { return sEnabled; }

} // namespace companion
