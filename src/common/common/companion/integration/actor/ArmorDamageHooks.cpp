
#include "companion/component/behavior/DamageResistant/DamageResistantBehavior.h"
#include "companion/component/behavior/Equippable/EquippableBehavior.h"

#include <ll/api/memory/Hook.h>

#include <mc/deps/shared_types/legacy/actor/ArmorSlot.h>
#include <mc/world/actor/Mob.h>
#include <mc/world/item/ItemStack.h>

#include <bitset>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    MobHurtArmorSlotsHook,
    ll::memory::HookPriority::Normal,
    Mob,
    &Mob::$hurtArmorSlots,
    void,
    ActorDamageSource const& source,
    int                      damage,
    std::bitset<5> const     hurtSlots
) {
    auto filtered = hurtSlots;
    for (size_t i = 0; i < filtered.size(); ++i) {
        if (!filtered.test(i)) continue;

        auto const& armor = getArmor(static_cast<SharedTypes::Legacy::ArmorSlot>(i));
        if (armor.isNull()) continue;

        if (!EquippableBehavior::allowsDurabilityDamage(armor) || DamageResistantBehavior::protects(armor, source)) {
            filtered.reset(i);
        }
    }

    origin(source, damage, filtered);
}

} // namespace companion
