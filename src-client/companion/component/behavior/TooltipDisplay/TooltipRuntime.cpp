#include "companion/component/behavior/TooltipDisplay/TooltipRuntime.h"

#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"

#include <ll/api/memory/Hook.h>
#include <ll/api/memory/Signature.h>

#include <cstdint>
#include <string>

namespace companion {

namespace {

void* sArmorAttributeFormatter = nullptr;
bool  sHooked                  = false;

} // namespace

// 26.51.1 RVA 0x24EA0D0: native appendArmorStat(std::string&, int, std::string const&).
// It builds a temporary string, not RedactableString. Only tooltip text uses this helper.
LL_STATIC_HOOK(
    TooltipArmorAttributeHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sArmorAttributeFormatter),
    void,
    std::string&       text,
    int                value,
    std::string const& key
) {
    if (!TooltipDisplayContext::hides(TooltipSection::Attributes)) {
        origin(text, value, key);
    }
}

ll::Expected<> enableTooltipRuntime() {
    if (sHooked) {
        return {};
    }

    using namespace ll::memory_literals;

    sArmorAttributeFormatter =
        "55 41 56 56 57 53 48 81 EC 00 01 00 00 48 8D AC 24 80 00 00 00 48 C7 45 78 FE FF FF FF 4C 89 C3 89 D7"_sig
            .resolve();
    if (!sArmorAttributeFormatter) {
        return ll::makeStringError("Armor tooltip formatter signature not found");
    }

    int const status = TooltipArmorAttributeHook::hook();
    if (status != 0) {
        sArmorAttributeFormatter = nullptr;
        return ll::makeStringError("Failed to hook armor tooltip formatter: " + std::to_string(status));
    }

    sHooked = true;
    return {};
}

void disableTooltipRuntime() {
    if (sHooked) {
        TooltipArmorAttributeHook::unhook();
        sHooked = false;
    }

    sArmorAttributeFormatter = nullptr;
}

} // namespace companion
