#include "companion/component/util/DamageCauseId.h"

#include "companion/component/util/Identifier.h"

#include <mc/world/actor/ActorDamageSource.h>

#include <array>
#include <string>
#include <utility>

namespace companion {

std::optional<SharedTypes::Legacy::ActorDamageCause> DamageCauseId::parse(std::string_view id) {
    if (id.starts_with("minecraft:")) id.remove_prefix(10);
    if (!Identifier::isValid(id) || id.find(':') != std::string_view::npos) return std::nullopt;

    using Cause = SharedTypes::Legacy::ActorDamageCause;
    // lookupCause logs an engine error for unknown user input. Build a read-only index from
    // valid native enum values instead; the sentinel None/All values are not damage causes.
    static auto const names = [] {
        std::array<std::pair<std::string, Cause>, static_cast<size_t>(Cause::All)> result;
        for (size_t i = 0; i < result.size(); ++i) {
            auto cause = static_cast<Cause>(i);
            result[i]  = {ActorDamageSource::lookupCauseName(cause), cause};
        }

        return result;
    }();

    for (auto const& [name, cause] : names) {
        if (id == name && !name.empty() && name != "none") return cause;
    }

    return std::nullopt;
}

} // namespace companion
