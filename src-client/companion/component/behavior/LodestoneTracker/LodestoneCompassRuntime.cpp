#include "companion/component/behavior/LodestoneTracker/LodestoneCompassRuntime.h"

#include "companion/component/behavior/LodestoneTracker/DisplayRenderHook.h"
#include "companion/component/behavior/LodestoneTracker/LodestoneCompassFrames.h"

#include <ll/api/event/EventBus.h>
#include <ll/api/event/client/ClientCancelJoinLevelEvent.h>
#include <ll/api/event/client/ClientExitLevelEvent.h>
#include <ll/api/event/client/ClientStartJoinLevelEvent.h>

#include <algorithm>
#include <atomic>
#include <exception>
#include <vector>

namespace companion {

namespace {

std::atomic_bool                    sEnabled{false};
std::vector<ll::event::ListenerPtr> sListeners;
LodestoneCompassFrames              sFrames;

} // namespace

ll::Expected<> enableLodestoneCompassRuntime() {
    if (sEnabled) return {};

    if (auto result = registerLodestoneFrameHooks(); !result) return result;
    if (auto result = registerLodestoneDisplayHook(); !result) {
        unregisterLodestoneFrameHooks();
        return result;
    }

    try {
        auto& bus = ll::event::EventBus::getInstance();
        sListeners.push_back(bus.emplaceListener<ll::event::ClientStartJoinLevelEvent>([](auto&) { sFrames.clear(); }));
        sListeners.push_back(bus.emplaceListener<ll::event::ClientExitLevelEvent>([](auto&) { sFrames.clear(); }));
        sListeners.push_back(bus.emplaceListener<ll::event::ClientCancelJoinLevelEvent>([](auto&) {
            sFrames.clear();
        }));
    } catch (std::exception const& error) {
        disableLodestoneCompassRuntime();
        return ll::makeStringError(error.what());
    }

    if (std::any_of(sListeners.begin(), sListeners.end(), [](auto const& listener) { return !listener; })) {
        disableLodestoneCompassRuntime();
        return ll::makeStringError("Could not register lodestone compass session listeners");
    }

    sEnabled = true;
    return {};
}

void disableLodestoneCompassRuntime() {
    sEnabled = false;
    for (auto it = sListeners.rbegin(); it != sListeners.rend(); ++it) {
        if (*it) ll::event::EventBus::getInstance().removeListener(*it);
    }

    sListeners.clear();
    unregisterLodestoneDisplayHook();
    unregisterLodestoneFrameHooks();
    sFrames.clear();
}

bool isLodestoneCompassRuntimeEnabled() { return sEnabled; }

LodestoneCompassFrames& lodestoneCompassFrames() { return sFrames; }

} // namespace companion
