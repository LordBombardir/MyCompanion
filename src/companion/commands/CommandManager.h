#pragma once

class CommandRegistry;

namespace companion {

class CommandManager final {
public:
    static void registerCommands(CommandRegistry& registry);
};

} // namespace companion
