#include "companion/component/behavior/Glider/GliderHooks.h"

#include "companion/Main.h"
#include "companion/component/behavior/Equippable/SlotUtils.h"
#include "companion/component/types/EquippableComponent.h"
#include "companion/component/types/GliderComponent.h"
#include "companion/component/types/MaxDamageComponent.h"
#include "companion/runtime/SignatureHooks.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <mc/deps/core/string/HashedString.h>
#include <mc/deps/ecs/gamerefs_entity/GameRefsEntity.h>
#include <mc/deps/game_refs/GameRefs.h>
#include <mc/deps/game_refs/StackRefResult.h>
#include <mc/world/item/Item.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/Tick.h>

#include <ll/api/memory/Hook.h>
#include <ll/api/memory/Signature.h>

#include <mc/deps/ecs/gamerefs_entity/EntityContext.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/ActorFlags.h>
#include <mc/world/actor/Mob.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/GameType.h>

namespace companion {

namespace {

std::atomic_bool sGliderEnabled{false};
void*            sUpdateDurabilityTarget = nullptr;
void*            sSetCanGlideTarget      = nullptr;

bool canItemGlide(ItemStackBase const& stack, SharedTypes::Legacy::EquipmentSlot currentSlot) {
    if (stack.isNull() || stack.mCount == 0 || !stack.mItem) {
        return false;
    }
    if (!GliderComponent::has(stack)) {
        return false;
    }

    if (stack.isDamageableItem()) {
        short const maxDamage =
            static_cast<short>(MaxDamageComponent::get(stack).value_or(stack.mItem->getMaxDamage()));
        if (stack.getDamageValue() >= maxDamage - 1) {
            return false;
        }
    }

    if (auto const eq = EquippableComponent::get(stack)) {
        if (eq->slot != currentSlot) {
            return false;
        }
    } else {
        if (currentSlot != SharedTypes::Legacy::EquipmentSlot::Torso) {
            return false;
        }
    }

    return true;
}

bool hasGliderEquipped(Actor const& actor) {
    for (int i = 0; i < 4; ++i) {
        auto const armorSlot = static_cast<SharedTypes::Legacy::ArmorSlot>(i);

        ItemStack const& stack = actor.getArmor(armorSlot);
        if (canItemGlide(stack, toEquipmentSlot(armorSlot))) {
            return true;
        }
    }

    return false;
}

void updateCustomGlidersDurability(Mob& mob) {
    if (mob.isClientSide()) {
        return;
    }

    auto const& level = mob.getLevel();
    if ((level.getCurrentTick().tickID % 20) != 0) {
        return;
    }

    for (int i = 0; i < 4; ++i) {
        auto const slot = static_cast<SharedTypes::Legacy::ArmorSlot>(i);

        ItemStack const& armor = mob.getArmor(slot);
        if (armor.isNull() || armor.mCount == 0) {
            continue;
        }

        // Chest slot with vanilla Elytra is already handled by original updateGlidingDurability
        static HashedString const kElytra{"minecraft:elytra"};
        if (slot == SharedTypes::Legacy::ArmorSlot::Torso && armor.isInstance(kElytra, false)) {
            continue;
        }

        if (GliderComponent::has(armor)) {
            ItemStack copy = armor;
            if (copy.hurtAndBreak(1, &mob)) {
                mob.setDamagedArmor(slot, copy);
            }

            if (!canItemGlide(copy, toEquipmentSlot(slot))) {
                if (!hasGliderEquipped(mob)) {
                    if (mob.isPlayer()) {
                        static_cast<Player&>(mob).stopGliding();
                    }
                }
            }
        }
    }
}

} // namespace

bool isGliderRuntimeEnabled() { return sGliderEnabled.load(); }

LL_AUTO_TYPE_INSTANCE_HOOK(
    PlayerTryStartGlidingHook,
    ll::memory::HookPriority::Normal,
    Player,
    &Player::tryStartGliding,
    bool
) {
    if (origin()) {
        return true;
    }

    if (isGliderRuntimeEnabled() && hasGliderEquipped(*this)) {
        if (!isOnGround() && !isInWater() && !getVehicle() && !isFlying()
            && (getPlayerGameType() != GameType::Spectator)) {
            startGliding();
            return true;
        }
    }

    return false;
}

LL_STATIC_HOOK(
    MobUpdateGlidingDurabilityHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sUpdateDurabilityTarget),
    void,
    Mob& mob
) {
    origin(mob);
    if (isGliderRuntimeEnabled() && mob.getStatusFlag(ActorFlags::Gliding)) {
        updateCustomGlidersDurability(mob);
    }
}

LL_STATIC_HOOK(
    SetCanGlideHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSetCanGlideTarget),
    void,
    EntityContext& entity,
    bool           canGlide
) {
    if (!canGlide && isGliderRuntimeEnabled()) {
        if (Actor* actor = Actor::tryGetFromEntity(entity, false)) {
            if (hasGliderEquipped(*actor)) canGlide = true;
        }
    }

    origin(entity, canGlide);
}

namespace {
using namespace ll::memory_literals;
constexpr std::array kHooks{
    // Function entry up through the ArmorFlyEnabledFlagComponent type hash.
    SignatureHook::bind<SetCanGlideHook>(
        "setCanGlide",
        "56 53 48 83 EC 58 89 D3 48 8B 05 ?? ?? ?? ?? 48 31 E0 48 89 44 24 50 48 8B 41 08 8B 71 10 48 89 C1 BA 8F 03 93 FA"_sig,
        sSetCanGlideTarget
    ),
    // TODO: Request MCAPI for Mob::updateGlidingDurability.
    SignatureHook::bind<MobUpdateGlidingDurabilityHook>(
        "Mob::updateGlidingDurability",
        "55 41 57 41 56 41 54 56 57 53 48 81 EC D0 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 48 FE FF FF FF 48 89 CE 48 8B 89 00 02 00 00"_sig,
        sUpdateDurabilityTarget
    ),
};
} // namespace

ll::Expected<> registerGliderHook() {
    if (sGliderEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) {
        Main::getInstance().getSelf().getLogger().warn("Could not install glider hooks: {}", result.error().message());
        return {};
    }
    if (auto result = registerGliderItemHook(); !result) {
        (void)removeSignatureHooks(kHooks);
        Main::getInstance().getSelf().getLogger().warn("Could not install glider hooks: {}", result.error().message());
        return {};
    }

    sGliderEnabled = true;
    return {};
}

void unregisterGliderHook() {
    sGliderEnabled = false;
    unregisterGliderItemHook();
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
