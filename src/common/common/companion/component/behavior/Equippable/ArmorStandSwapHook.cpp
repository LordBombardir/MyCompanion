#include "companion/component/behavior/Equippable/EquippableBehavior.h"

#include "companion/Main.h"
#include "companion/interop/ArmorStandSwapCapture.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/actor/ArmorStand.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStack.h>

#include <array>
#include <atomic>
#include <cstring>

namespace companion {

static void*            sSwapTarget = nullptr;
static std::atomic_bool sEnabled{false};

LL_STATIC_HOOK(
    ArmorStandSwapHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSwapTarget),
    void,
    void* callback
) {
    if (sEnabled) {
        ArmorStandSwapCapture capture{};
        std::memcpy(&capture, callback, sizeof(capture));
        auto const& held = capture.mPlayer->getItemInHandSlot(capture.mHand);
        if (!held.isNull() && held.mCount > 0) {
            auto const eq = EquippableComponent::get(held);
            if (eq && !eq->canBeEquippedBy(*capture.mStand)) return;
        }
    }

    origin(callback);
}

using ll::memory_literals::operator""_sig;

// TODO: Request an API for the ArmorStand equipment swap action. The old
// _trySwapItem body is now in the interaction's deferred swap callback.
static constexpr std::array Hooks{SignatureHook::bind<ArmorStandSwapHook>(
    "ArmorStand equipment swap callback",
#ifdef LL_PLAT_C
    "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 58 02 00 00 48 8D AC 24 80 00 00 00 0F 29 B5 C0 01 00 00 48 C7 85 B8 01 00 00 FE FF FF FF 4C 8B 79 08 48 8B 79 10 0F B6 41 1C"_sig,
#else
    "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 68 02 00 00 48 8D AC 24 80 00 00 00 0F 29 B5 D0 01 00 00 48 C7 85 C8 01 00 00 FE FF FF FF 4C 8B 79 08 48 8B 79 10 0F B6 41 1C"_sig,
#endif
    sSwapTarget
)};

ll::Expected<> registerArmorStandSwapHook() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(Hooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterArmorStandSwapHook() {
    sEnabled = false;
    if (!removeSignatureHooks(Hooks)) {
        Main::getInstance().getSelf().getLogger().warn("Could not remove armor stand swap hook");
    }
}

} // namespace companion
