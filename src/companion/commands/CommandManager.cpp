#include "companion/commands/CommandManager.h"

#include "companion/Main.h"
#include "companion/commands/types/DataCommand.h"

#include <ll/api/command/CommandHandle.h>
#include <ll/api/command/CommandRegistrar.h>

namespace companion {

void CommandManager::registerCommands(CommandRegistry& registry) {
    using commands::DataCommand;

    if (auto const* signature = registry.findCommand(DataCommand::getName())) {
        if (signature->name != DataCommand::getName() || signature->description != DataCommand::getDescription()
            || signature->permissionLevel != DataCommand::getRequirement()) {
            Main::getInstance().getSelf().getLogger().warn("Cannot register /data: the name is already in use");
            return;
        }

        if (!signature->overloads.empty()) return;
    }

    auto& data = ll::command::CommandRegistrar::getServerInstance().getOrCreateCommand(
        DataCommand::getName(),
        DataCommand::getDescription(),
        DataCommand::getRequirement(),
        DataCommand::getFlag()
    );
    data.overload().execute(&DataCommand::execute);
}

} // namespace companion
