#include "companion/component/behavior/Profile/ProfileBehavior.h"

#include "companion/component/types/ProfileComponent.h"

#include <fmt/format.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

bool ProfileBehavior::isPlayerHead(ItemStackBase const& stack) {
    if (stack.isNull() || !stack.mItem) {
        return false;
    }

    auto const name = stack.getRawNameId();

    std::string_view id = name;
    if (id.starts_with("minecraft:")) {
        id.remove_prefix(10);
    }

    return id == "player_head" || (id == "skull" && stack.getAuxValue() == 3);
}

std::optional<std::string> ProfileBehavior::getHeadName(ItemStackBase const& stack) {
    if (!isPlayerHead(stack)) {
        return std::nullopt;
    }

    if (auto profile = ProfileComponent::get(stack); profile && profile->mName) {
        return fmt::format("{}'s Head", *profile->mName);
    }

    return std::nullopt;
}

} // namespace companion
