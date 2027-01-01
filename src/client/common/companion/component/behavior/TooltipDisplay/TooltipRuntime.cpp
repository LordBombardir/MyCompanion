#include "companion/component/behavior/TooltipDisplay/TooltipRuntime.h"

#include "companion/Main.h"
#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"

#include <ll/api/memory/Hook.h>

#include <array>
#include <cstdint>
#include <string>

namespace companion {

static void* sArmorAttributeFormatter = nullptr;

// TODO: Request MCAPI for the native armor attribute formatter.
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

static auto tooltipHookGroups() {
    using namespace ll::memory_literals;
    static constexpr std::array ArmorHooks{SignatureHook::bind<TooltipArmorAttributeHook>(
        "armor tooltip formatter",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC F8 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 70 FE FF FF FF 4C 89 C3 41 89 D6"_sig,
        sArmorAttributeFormatter
    )};
    return std::array{
        std::span<SignatureHook const>{ArmorHooks},
        attributeTooltipHooks(),
        blockTooltipHooks(),
        itemTooltipHooks(),
        sharedTooltipHooks(),
        recordTooltipHooks(),
        instrumentTooltipHooks(),
    };
}

ll::Expected<> enableTooltipRuntime() {
    auto const groups = tooltipHookGroups();
    for (auto it = groups.begin(); it != groups.end(); ++it) {
        if (auto result = installSignatureHooks(*it); !result) {
            while (it != groups.begin()) {
                if (!removeSignatureHooks(*--it)) {
                    Main::getInstance().getSelf().getLogger().warn("Could not roll back tooltip hooks");
                }
            }
            return result;
        }
    }
    return {};
}

void disableTooltipRuntime() {
    auto const groups = tooltipHookGroups();
    for (auto it = groups.rbegin(); it != groups.rend(); ++it) {
        if (!removeSignatureHooks(*it)) {
            Main::getInstance().getSelf().getLogger().warn("Could not remove tooltip hooks");
        }
    }
}

} // namespace companion
