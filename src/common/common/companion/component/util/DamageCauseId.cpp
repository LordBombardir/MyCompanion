#include "companion/component/util/DamageCauseId.h"

#include "companion/component/util/Identifier.h"
#include "companion/interop/X64RipRelative.h"

#include <ll/api/memory/Signature.h>
#include <mc/util/BidirectionalUnorderedMap.h>

#include <string>

namespace companion {

using DamageCauseEnum    = SharedTypes::Legacy::ActorDamageCause;
using DamageCauseNameMap = BidirectionalUnorderedMap<std::string, DamageCauseEnum>;
static_assert(offsetof(DamageCauseNameMap, mLeft) == 0x40);

static DamageCauseNameMap const* causeNames() {
    using namespace ll::memory_literals;
    // TODO: Request MCAPI for ActorDamageSource::lookupCauseName.
    // The LEA in the native map initializer addresses the forward lookup table.
    static auto const* names = []() -> DamageCauseNameMap const* {
        auto const* lea =
            "48 8D 0D ?? ?? ?? ?? 48 8D 95 20 06 00 00 E8 ?? ?? ?? ?? 90 C7 05 ?? ?? ?? ?? 00 00 00 00"_sig.resolve();
        return lea ? reinterpret_cast<DamageCauseNameMap const*>(ripRelativeAddress(lea)) : nullptr;
    }();
    return names;
}

std::optional<DamageCauseEnum> DamageCauseId::parse(std::string_view id) {
    if (id.starts_with("minecraft:")) id.remove_prefix(10);
    if (!Identifier::isValid(id) || id.find(':') != std::string_view::npos) return std::nullopt;

    auto const* names = causeNames();
    if (!names) return std::nullopt;
    auto const it = names->mRight.find(std::string(id));
    if (it != names->mRight.end() && name(it->second) == id) return it->second;
    return std::nullopt;
}

std::string_view DamageCauseId::name(DamageCauseEnum cause) {
    if (cause <= DamageCauseEnum::None || cause >= DamageCauseEnum::All) return {};
    auto const* names = causeNames();
    if (!names) return {};
    auto const it = names->mLeft.find(cause);
    return it != names->mLeft.end() && it->second != "none" ? std::string_view(it->second) : std::string_view{};
}

} // namespace companion
