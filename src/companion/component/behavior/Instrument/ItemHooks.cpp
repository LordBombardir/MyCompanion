#include "companion/component/behavior/Instrument/InstrumentUseContext.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/GoatHornItem.h>

#include <array>
#include <atomic>

namespace companion {
namespace {
void*            sHornUseTarget = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

LL_STATIC_HOOK(
    GoatHornInstrumentUseHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sHornUseTarget),
    ItemStack&,
    GoatHornItem const& horn,
    ItemStack&          item,
    Player&             player,
    HandSlot            hand
) {
    if (!sEnabled) return origin(horn, item, player, hand);
    InstrumentUseContext const context(player, item);
    return origin(horn, item, player, hand);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for GoatHornItem::use.
constexpr std::array kHooks{SignatureHook::bind<GoatHornInstrumentUseHook>(
    "GoatHornItem::use",
#ifdef LL_PLAT_C
    "55 41 57 41 56 41 54 56 57 53 48 81 EC 10 02 00 00 48 8D AC 24 80 00 00 00 48 C7 85 88 01 00 00 FE FF FF FF 45 88 CF 4C 89 C7 48 89 D6"_sig,
#else
    "55 41 57 41 56 41 54 56 57 53 48 81 EC 10 02 00 00 48 8D AC 24 80 00 00 00 48 C7 85 88 01 00 00 FE FF FF FF 45 88 CE"_sig,
#endif
    sHornUseTarget
)};
} // namespace

ll::Expected<> registerInstrumentUseHook() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterInstrumentUseHook() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    InstrumentSynchronizedSoundHook,
    ll::memory::HookPriority::Normal,
    Actor,
    &Actor::playSynchronizedSound,
    void,
    SharedTypes::Legacy::LevelSoundEvent event,
    Vec3 const&                          position,
    int                                  data,
    bool                                 global,
    std::optional<Vec3> const&           fireAtPosition
) {
    if (!InstrumentUseContext::replaceSound(*this, event, position)) {
        origin(event, position, data, global, fireAtPosition);
    }
}

} // namespace companion
