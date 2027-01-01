#include "companion/Main.h"
#include "companion/component/types/FireworkExplosionComponent.h"
#include "companion/integration/item/FireworkHooks.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/FireworkChargeItem.h>
#include <mc/world/item/ItemStackBase.h>

#include <array>
#include <atomic>

namespace companion {

static void*            sExplosionTarget = nullptr;
static std::atomic_bool sEnabled{false};

LL_STATIC_HOOK(
    FireworkExplosionInitializationHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sExplosionTarget),
    void,
    ItemStackBase&            item,
    FireworkChargeItem::Shape shape,
    std::vector<uchar>        colors,
    std::vector<uchar>        fadeColors,
    bool                      trail,
    bool                      flicker
) {
    auto const explosion = sEnabled ? FireworkExplosionComponent::get(item) : std::nullopt;

    auto saved = explosion && item.mUserData ? std::make_unique<CompoundTag>(*item.mUserData) : nullptr;
    origin(item, shape, std::move(colors), std::move(fadeColors), trail, flicker);

    // Give/replaceitem initialize vanilla fireworks after addComponents and
    // replace the entire user tag. Preserve the explicit component patch.
    if (saved) {
        item.setUserData(std::move(saved));
        FireworkExplosionComponent{}.apply(item, explosion->toNbt());
    }
}

using ll::memory_literals::operator""_sig;

// TODO: Request MCAPI for FireworkChargeItem::_initFireworkChargeItem.
static constexpr std::array Hooks{SignatureHook::bind<FireworkExplosionInitializationHook>(
    "FireworkChargeItem::_initFireworkChargeItem",
    "55 41 57 41 56 41 54 56 57 53 48 81 EC 00 02 00 00 48 8D AC 24 80 00 00 00 44 0F 29 85 70 01 00 00 0F 29 BD 60 01 00 00 0F 29 B5 50 01 00 00 48 C7 85 48 01 00 00 FE FF FF FF 4C 89 8D 28 01 00 00"_sig,
    sExplosionTarget
)};

ll::Expected<> registerFireworkExplosionHook() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(Hooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterFireworkExplosionHook() {
    sEnabled = false;
    if (!removeSignatureHooks(Hooks)) {
        Main::getInstance().getSelf().getLogger().warn("Could not remove firework explosion hook");
    }
}

} // namespace companion
