#include "companion/commands/types/DataCommand.h"

#include "companion/component/ComponentRegistry.h"

#include <mc/server/commands/CommandOrigin.h>
#include <mc/server/commands/CommandOutput.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStack.h>

namespace companion::commands {

void DataCommand::execute(CommandOrigin const& origin, CommandOutput& output) {
    auto const* entity = origin.getEntity();
    if (!entity || !entity->isPlayer()) {
        output.error("Run /data in game as a player.");
        return;
    }

    auto const& player = static_cast<Player const&>(*entity);

    auto const& item = player.getSelectedItem();
    if (item.isNull() || item.mCount == 0) {
        output.error("Hold an item in your main hand.");
        return;
    }

    auto const components = ComponentRegistry::getInstance().readStack(item);

    output.success(
        "{} x{}: {} item components",
        item.getTypeName(),
        static_cast<unsigned>(item.mCount),
        components.size()
    );
    for (auto const& [id, value] : components.mTags) {
        output.success("{} = {}", id, value.toSnbt(SnbtFormat::Minimize));
    }
}

} // namespace companion::commands
