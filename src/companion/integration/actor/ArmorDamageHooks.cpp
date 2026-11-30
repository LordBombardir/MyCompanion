#include "companion/integration/actor/ArmorDamageHooks.h"

#include "companion/component/behavior/DamageResistant/DamageResistantBehavior.h"
#include "companion/component/behavior/Equippable/EquippableBehavior.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>

#include <mc/deps/shared_types/legacy/actor/ArmorSlot.h>
#include <mc/world/actor/Mob.h>
#include <mc/world/item/ItemStack.h>

#include <array>
#include <atomic>
#include <bitset>

namespace companion {
namespace {
void*            sHurtArmorTarget = nullptr;
std::atomic_bool sEnabled{false};
} // namespace

LL_STATIC_HOOK(
    MobHurtArmorSlotsHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sHurtArmorTarget),
    void,
    Mob&                     mob,
    ActorDamageSource const& source,
    int                      damage,
    std::bitset<5> const     hurtSlots
) {
    if (!sEnabled) return origin(mob, source, damage, hurtSlots);
    auto filtered = hurtSlots;
    for (size_t i = 0; i < filtered.size(); ++i) {
        if (!filtered.test(i)) continue;

        auto const& armor = mob.getArmor(static_cast<SharedTypes::Legacy::ArmorSlot>(i));
        if (armor.isNull()) continue;

        if (!EquippableBehavior::allowsDurabilityDamage(armor) || DamageResistantBehavior::protects(armor, source)) {
            filtered.reset(i);
        }
    }

    origin(mob, source, damage, filtered);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for Mob::hurtArmorSlots.
constexpr std::array kHooks{SignatureHook::bind<MobHurtArmorSlotsHook>(
    "Mob::hurtArmorSlots",
    "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 38 05 00 00 48 8D AC 24 80 00 00 00 0F 29 B5 A0 04 00 00 48 C7 85 98 04 00 00 FE FF FF FF 45 85 C9"_sig,
    sHurtArmorTarget
)};
} // namespace

ll::Expected<> registerArmorDamageHook() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterArmorDamageHook() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
