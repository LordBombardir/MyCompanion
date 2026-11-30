#include "companion/component/util/DamageCauseId.h"

#include "companion/component/util/Identifier.h"
#include "companion/interop/X64RipRelative.h"

#include <ll/api/memory/Signature.h>
#include <mc/util/BidirectionalUnorderedMap.h>

#include <string>

namespace companion {
namespace {

using Cause      = SharedTypes::Legacy::ActorDamageCause;
using CauseNames = BidirectionalUnorderedMap<std::string, Cause>;
static_assert(offsetof(CauseNames, mLeft) == 0x40);

CauseNames const* causeNames() {
    using namespace ll::memory_literals;
    // TODO: Request MCAPI for ActorDamageSource::lookupCause and lookupCauseName.
    // The LEA in the native map initializer addresses the forward lookup table.
    static auto const* names = []() -> CauseNames const* {
        auto const* lea =
            "48 8D 0D ?? ?? ?? ?? 48 8D 95 20 06 00 00 E8 ?? ?? ?? ?? 90 C7 05 ?? ?? ?? ?? 00 00 00 00"_sig.resolve();
        return lea ? reinterpret_cast<CauseNames const*>(ripRelativeAddress(lea)) : nullptr;
    }();
    return names;
}

} // namespace

std::optional<Cause> DamageCauseId::parse(std::string_view id) {
    if (id.starts_with("minecraft:")) id.remove_prefix(10);
    if (!Identifier::isValid(id) || id.find(':') != std::string_view::npos) return std::nullopt;

    auto const* names = causeNames();
    if (!names) return std::nullopt;
    auto const it = names->mRight.find(std::string(id));
    if (it != names->mRight.end() && name(it->second) == id) return it->second;
    return std::nullopt;
}

std::string_view DamageCauseId::name(Cause cause) {
    if (cause <= Cause::None || cause >= Cause::All) return {};
    auto const* names = causeNames();
    if (!names) return {};
    auto const it = names->mLeft.find(cause);
    return it != names->mLeft.end() && it->second != "none" ? std::string_view(it->second) : std::string_view{};
}

} // namespace companion
