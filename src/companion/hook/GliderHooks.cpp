#include "companion/hook/GliderHooks.h"

#include "companion/component/types/EquippableComponent.h"
#include "companion/component/types/GliderComponent.h"
#include "companion/component/types/MaxDamageComponent.h"
#include "companion/hook/util/SlotUtils.h"

#include <ll/api/memory/Hook.h>
#include <ll/api/memory/Signature.h>

#include <mc/deps/ecs/gamerefs_entity/EntityContext.h>
#include <mc/deps/ecs/gamerefs_entity/GameRefsEntity.h>
#include <mc/deps/game_refs/GameRefs.h>
#include <mc/deps/game_refs/StackRefResult.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/ActorDamageSource.h>
#include <mc/world/actor/ActorFlags.h>
#include <mc/world/actor/Mob.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/actor/provider/MobGliding.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/VanillaItemNames.h>
#include <mc/world/level/GameType.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/Tick.h>

#include <bitset>
#include <cstring>

namespace companion {

namespace {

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
        if (slot == SharedTypes::Legacy::ArmorSlot::Torso && armor.isInstance(VanillaItemNames::Elytra(), false)) {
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

    if (hasGliderEquipped(*this)) {
        if (!isOnGround() && !isInWater() && !getVehicle() && !isFlying()
            && (getPlayerGameType() != GameType::Spectator)) {
            startGliding();
            return true;
        }
    }

    return false;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    MobUpdateGlidingDurabilityHook,
    ll::memory::HookPriority::Normal,
    Mob,
    &Mob::updateGlidingDurability,
    void
) {
    origin();
    if (getStatusFlag(ActorFlags::Gliding)) {
        updateCustomGlidersDurability(*this);
    }
}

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
    std::bitset<5> filtered = hurtSlots;
    for (size_t i = 0; i < 5; ++i) {
        if (filtered.test(i)) {
            auto const slot = static_cast<SharedTypes::Legacy::ArmorSlot>(i);

            ItemStack const& armor = getArmor(slot);
            if (!armor.isNull() && armor.mCount > 0) {
                if (auto const eq = EquippableComponent::get(armor)) {
                    if (!eq->damageOnHurt) {
                        filtered.reset(i);
                    }
                }
            }
        }
    }

    origin(source, damage, filtered);
}

using SetCanGlideFn                       = void (*)(EntityContext&, bool);
static SetCanGlideFn sOriginalSetCanGlide = nullptr;

static void setCanGlideDetour(EntityContext& entity, bool canGlide) {
    if (!canGlide) {
        if (Actor* actor = Actor::tryGetFromEntity(entity, false)) {
            if (hasGliderEquipped(*actor)) {
                canGlide = true;
            }
        }
    }

    if (sOriginalSetCanGlide) {
        sOriginalSetCanGlide(entity, canGlide);
    }
}

static void* findSetCanGlide() {
    void const* fallFlyFn = reinterpret_cast<void const*>(&MobGliding::getFallFlyTicks);
    if (!fallFlyFn) {
        return nullptr;
    }

    auto const* code = reinterpret_cast<uint8_t const*>(fallFlyFn);
    // Handle IAT thunk (jmp qword ptr [rip + offset])
    if (code[0] == 0xFF && code[1] == 0x25) {
        int32_t const rel       = *reinterpret_cast<int32_t const*>(code + 2);
        void* const*  targetPtr = reinterpret_cast<void* const*>(code + 6 + rel);

        code = reinterpret_cast<uint8_t const*>(*targetPtr);
    } else if (code[0] == 0xE9) {
        // Handle jmp rel32
        int32_t const rel = *reinterpret_cast<int32_t const*>(code + 1);

        code = code + 5 + rel;
    }

    if (!code) {
        return nullptr;
    }

    // Pattern: mov edx, 0xFA93038F (BA 8F 03 93 FA)
    // 0xFA93038F is entt::type_id<ArmorFlyEnabledFlagComponent>().hash()
    static constexpr uint8_t kPattern[] = {0xBA, 0x8F, 0x03, 0x93, 0xFA};

    constexpr size_t kScanRange    = 1024;
    size_t           patternOffset = 0;
    bool             found         = false;

    for (size_t i = 0x40; i + sizeof(kPattern) <= kScanRange; ++i) {
        if (std::memcmp(code + i, kPattern, sizeof(kPattern)) == 0) {
            patternOffset = i;

            found = true;
            break;
        }
    }

    if (found) {
        // push rsi (56), push rbx (53), sub rsp, imm8 (48 83 ec)
        for (size_t i = patternOffset; i > 0; --i) {
            if (code[i] == 0x56 && code[i + 1] == 0x53 && code[i + 2] == 0x48 && code[i + 3] == 0x83
                && code[i + 4] == 0xEC) {
                return const_cast<void*>(reinterpret_cast<void const*>(code + i));
            }
            if (code[i - 1] == 0xCC) {
                return const_cast<void*>(reinterpret_cast<void const*>(code + i));
            }
        }
    }

    return nullptr;
}

ll::Expected<> registerGliderHook() {
    void* target = findSetCanGlide();
    if (!target) {
        // if dynamic search failed
        using namespace ll::memory_literals;

        // clang-format off
#ifdef LL_PLAT_S
        static constexpr auto kSig = "56 53 48 83 EC 48 89 D3 48 8B 41 08 8B 71 10 48 89 C1 BA 8F 03 93 FA"_sig;
#else
        static constexpr auto kSig = "56 53 48 83 EC 58 89 D3 48 8B 05 ?? ?? ?? ?? 48 31 E0 48 89 44 24 50 48 8B 41 08 8B 71 10 48 89 C1 BA 8F 03 93 FA"_sig;
#endif
        target = kSig.resolve();
        // clang-format on
    }

    if (!target) {
        return ll::makeStringError(
            "Could not resolve setCanGlide (dynamic search and signature failed); full Java glider disabled"
        );
    }

    int const status = ll::memory::hook(
        target,
        reinterpret_cast<void*>(&setCanGlideDetour),
        reinterpret_cast<void**>(&sOriginalSetCanGlide),
        ll::memory::HookPriority::Normal
    );
    if (status == 0) {
        return {};
    }

    return ll::makeStringError(fmt::format("Failed to hook setCanGlide (code: {}); full Java glider disabled", status));
}

} // namespace companion
