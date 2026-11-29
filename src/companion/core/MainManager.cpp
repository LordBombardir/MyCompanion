#include "companion/core/MainManager.h"

#include "companion/commands/CommandManager.h"
#include "companion/component/ComponentRegistry.h"
#include "companion/core/Platform.h"
#include "companion/runtime/RuntimeManager.h"

#include <exception>
#include <fmt/format.h>
#include <ll/api/event/EventBus.h>
#include <ll/api/event/command/ServerCommandRegisterEvent.h>
#include <ll/api/service/Bedrock.h>

namespace companion {
namespace {

ll::event::ListenerPtr sCommandRegisterListener;

} // namespace

ll::Expected<> MainManager::initModWhileLoading([[maybe_unused]] ll::mod::NativeMod& mod) {
    ComponentRegistry::getInstance().registerBuiltins();
    return {};
}

ll::Expected<> MainManager::initModWhileEnabling([[maybe_unused]] ll::mod::NativeMod& mod) {
    if (auto res = RuntimeManager::init(); !res) {
        return res;
    }

    if (auto res = initPlatform(); !res) {
        RuntimeManager::disable();
        return res;
    }

    try {
        auto& bus                = ll::event::EventBus::getInstance();
        sCommandRegisterListener = bus.emplaceListener<ll::event::ServerCommandRegisterEvent>(
            [](ll::event::ServerCommandRegisterEvent& event) {
                CommandManager::registerCommands(event.commandRegistry());
            }
        );

        if (!sCommandRegisterListener) {
            disableMod();
            return ll::makeStringError("Could not subscribe to ServerCommandRegisterEvent");
        }
    } catch (std::exception const& error) {
        disableMod();
        return ll::makeStringError(fmt::format("Could not register commands: {}", error.what()));
    }

    return {};
}

ll::Expected<> MainManager::disableMod() {
    if (sCommandRegisterListener) {
        ll::event::EventBus::getInstance().removeListener(sCommandRegisterListener);
        sCommandRegisterListener.reset();
    }

    auto platformRes = disablePlatform();

    auto runtimeRes = RuntimeManager::disable();
    if (!runtimeRes) {
        return runtimeRes;
    }

    return platformRes;
}

} // namespace companion
