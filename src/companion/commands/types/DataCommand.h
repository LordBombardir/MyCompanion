#pragma once

#include <mc/server/commands/CommandFlag.h>
#include <mc/server/commands/CommandPermissionLevel.h>

class CommandOrigin;
class CommandOutput;

namespace companion::commands {

class DataCommand final {
public:
    static constexpr char const* getName() { return "data"; }
    static constexpr char const* getDescription() {
        return "Show the components of the item in your main hand";
    }
    static constexpr CommandPermissionLevel getRequirement() { return CommandPermissionLevel::GameDirectors; }

    static CommandFlag getFlag() { return CommandFlagValue::NotCheat; }

    static void execute(CommandOrigin const& origin, CommandOutput& output);
};

} // namespace companion::commands
