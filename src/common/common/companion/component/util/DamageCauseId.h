#pragma once

#include <mc/deps/shared_types/legacy/actor/ActorDamageCause.h>

#include <optional>
#include <string_view>

namespace companion {

class DamageCauseId final {
public:
    [[nodiscard]] static std::optional<SharedTypes::Legacy::ActorDamageCause> parse(std::string_view id);
    [[nodiscard]] static std::string_view name(SharedTypes::Legacy::ActorDamageCause cause);
};

} // namespace companion
