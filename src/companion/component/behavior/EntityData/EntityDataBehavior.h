#pragma once

#include "companion/component/structs/EntityData.h"

#include <optional>

class Actor;

namespace companion {

class EntityDataBehavior final {
public:
    // Prepare a complete saved snapshot for native loading. The spawn integration
    // owns the actor and its load helper; this does not construct another entity.
    [[nodiscard]] static std::optional<CompoundTag>
    merge(std::string_view actorId, CompoundTag const& saved, EntityData const& data);

    // Runs after native spawn reload, with dimension and identity assigned.
    static bool apply(Actor& actor, EntityData const& data);
};

} // namespace companion
