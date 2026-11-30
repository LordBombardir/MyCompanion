#include "companion/component/behavior/EntityData/EntityDataSpawnContext.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/ArrowItem.h>
#include <mc/world/item/EggItem.h>
#include <mc/world/item/ExperiencePotionItem.h>
#include <mc/world/item/FireChargeItem.h>
#include <mc/world/item/IceBombItem.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/LingeringPotionItem.h>
#include <mc/world/item/SnowballItem.h>
#include <mc/world/item/SplashPotionItem.h>
#include <mc/world/item/components/ComponentItem.h>
#include <mc/world/level/BlockSource.h>
#include <mc/world/level/Level.h>

#include <array>
#include <atomic>

namespace companion {
namespace {

std::atomic_bool sEnabled{false};

template <class Spawn>
Actor* spawnWithEntityData(BlockSource& region, ItemStack const& stack, Spawn spawn) {
    EntityDataSpawnContext entityData(
        stack,
        nullptr,
        region.getLevel().isClientSide(),
        nullptr,
        EntityDataSpawnContext::ApplicationPoint::OperationComplete
    );
    auto* actor = spawn();
    entityData.finish(actor);
    return actor;
}

} // namespace

// In particular, arrows use the ammunition stack rather than the shooter's bow.
// Attribution, velocity and ammunition effects are assigned by the native path
// before applying the component to its returned, initialized projectile.
#define COMPANION_HOOK_ITEM_PROJECTILE(Type)                                                                           \
    LL_AUTO_TYPE_INSTANCE_HOOK(                                                                                        \
        Type##ProjectileComponentsHook,                                                                                \
        ll::memory::HookPriority::Normal,                                                                              \
        Type,                                                                                                          \
        &Type::$createProjectileActor,                                                                                 \
        Actor*,                                                                                                        \
        BlockSource&     region,                                                                                       \
        ItemStack const& stack,                                                                                        \
        Vec3 const&      position,                                                                                     \
        Vec3 const&      direction                                                                                     \
    ) {                                                                                                                \
        return spawnWithEntityData(region, stack, [&] { return origin(region, stack, position, direction); });         \
    }

COMPANION_HOOK_ITEM_PROJECTILE(ComponentItem)
COMPANION_HOOK_ITEM_PROJECTILE(FireChargeItem)
#undef COMPANION_HOOK_ITEM_PROJECTILE

#define COMPANION_HOOK_NATIVE_PROJECTILE(Type)                                                                         \
    namespace {                                                                                                        \
    void* s##Type##Target = nullptr;                                                                                   \
    }                                                                                                                  \
    LL_STATIC_HOOK(                                                                                                    \
        Type##ProjectileComponentsHook,                                                                                \
        ll::memory::HookPriority::Normal,                                                                              \
        reinterpret_cast<std::uintptr_t>(s##Type##Target),                                                             \
        Actor*,                                                                                                        \
        Type const&      item,                                                                                         \
        BlockSource&     region,                                                                                       \
        ItemStack const& stack,                                                                                        \
        Vec3 const&      position,                                                                                     \
        Vec3 const&      direction                                                                                     \
    ) {                                                                                                                \
        auto const spawn = [&] { return origin(item, region, stack, position, direction); };                           \
        return sEnabled ? spawnWithEntityData(region, stack, spawn) : spawn();                                         \
    }

COMPANION_HOOK_NATIVE_PROJECTILE(ArrowItem)
COMPANION_HOOK_NATIVE_PROJECTILE(EggItem)
COMPANION_HOOK_NATIVE_PROJECTILE(ExperiencePotionItem)
COMPANION_HOOK_NATIVE_PROJECTILE(IceBombItem)
COMPANION_HOOK_NATIVE_PROJECTILE(LingeringPotionItem)
COMPANION_HOOK_NATIVE_PROJECTILE(SnowballItem)
COMPANION_HOOK_NATIVE_PROJECTILE(SplashPotionItem)
#undef COMPANION_HOOK_NATIVE_PROJECTILE

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for the createProjectileActor overrides listed below.
constexpr std::array kHooks{
    SignatureHook::bind<ArrowItemProjectileComponentsHook>(
        "ArrowItem::createProjectileActor",
        "55 41 57 41 56 41 54 56 57 53 48 81 EC 10 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 88 00 00 00 FE FF FF FF 4C 89 CB 4C 89 C6"_sig,
        sArrowItemTarget
    ),
    SignatureHook::bind<EggItemProjectileComponentsHook>(
        "EggItem::createProjectileActor",
        "55 41 57 41 56 41 54 56 57 53 48 81 EC 10 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 88 00 00 00 FE FF FF FF 4C 89 CF"_sig,
        sEggItemTarget
    ),
    SignatureHook::bind<ExperiencePotionItemProjectileComponentsHook>(
        "ExperiencePotionItem::createProjectileActor",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 08 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 80 00 00 00 FE FF FF FF 4D 89 CE 4C 89 C6 48 89 D3 48 89 CF 4C 8B AD F0 00 00 00 48 8B 02 48 8B 80 58 01 00 00 48 89 D1 FF 15 ?? ?? ?? ?? 48 8B 08 48 8B 91 A8 00 00 00 48 89 C1 48 89 D0 FF 15 ?? ?? ?? ?? 49 89 C7 0F 57 C0 0F 29 45 60 48 C7 45 70 00 00 00 00 48 C7 45 78 0F 00 00 00 4C 8D 65 B0 4C 8D 45 60 4C 89 E1 BA 44 00 40 00"_sig,
        sExperiencePotionItemTarget
    ),
    SignatureHook::bind<IceBombItemProjectileComponentsHook>(
        "IceBombItem::createProjectileActor",
        "55 41 57 41 56 56 57 53 48 81 EC 08 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 80 00 00 00 FE FF FF FF 4C 89 CF 48 89 D6 4C 8B BD E0 00 00 00 48 8B 02 48 8B 80 58 01 00 00 48 89 D1 FF 15 ?? ?? ?? ?? 48 8B 08 48 8B 91 A8 00 00 00 48 89 C1 48 89 D0 FF 15 ?? ?? ?? ?? 48 89 C3 0F 57 C0 0F 29 45 60 48 C7 45 70 00 00 00 00 48 C7 45 78 0F 00 00 00 4C 8D 75 B0 4C 8D 45 60 4C 89 F1 BA 6A 00 40 00"_sig,
        sIceBombItemTarget
    ),
    SignatureHook::bind<LingeringPotionItemProjectileComponentsHook>(
        "LingeringPotionItem::createProjectileActor",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 08 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 80 00 00 00 FE FF FF FF 4D 89 CE 4C 89 C6 48 89 D3 48 89 CF 4C 8B AD F0 00 00 00 48 8B 02 48 8B 80 58 01 00 00 48 89 D1 FF 15 ?? ?? ?? ?? 48 8B 08 48 8B 91 A8 00 00 00 48 89 C1 48 89 D0 FF 15 ?? ?? ?? ?? 49 89 C7 0F 57 C0 0F 29 45 60 48 C7 45 70 00 00 00 00 48 C7 45 78 0F 00 00 00 4C 8D 65 B0 4C 8D 45 60 4C 89 E1 BA 65 00 40 00"_sig,
        sLingeringPotionItemTarget
    ),
    SignatureHook::bind<SnowballItemProjectileComponentsHook>(
        "SnowballItem::createProjectileActor",
        "55 41 57 41 56 56 57 53 48 81 EC 08 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 80 00 00 00 FE FF FF FF 4C 89 CF 48 89 D6 4C 8B BD E0 00 00 00 48 8B 02 48 8B 80 58 01 00 00 48 89 D1 FF 15 ?? ?? ?? ?? 48 8B 08 48 8B 91 A8 00 00 00 48 89 C1 48 89 D0 FF 15 ?? ?? ?? ?? 48 89 C3 0F 57 C0 0F 29 45 60 48 C7 45 70 00 00 00 00 48 C7 45 78 0F 00 00 00 4C 8D 75 B0 4C 8D 45 60 4C 89 F1 BA 51 00 40 00"_sig,
        sSnowballItemTarget
    ),
    SignatureHook::bind<SplashPotionItemProjectileComponentsHook>(
        "SplashPotionItem::createProjectileActor",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 08 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 80 00 00 00 FE FF FF FF 4D 89 CE 4C 89 C6 48 89 D3 48 89 CF 4C 8B AD F0 00 00 00 48 8B 02 48 8B 80 58 01 00 00 48 89 D1 FF 15 ?? ?? ?? ?? 48 8B 08 48 8B 91 A8 00 00 00 48 89 C1 48 89 D0 FF 15 ?? ?? ?? ?? 49 89 C7 0F 57 C0 0F 29 45 60 48 C7 45 70 00 00 00 00 48 C7 45 78 0F 00 00 00 4C 8D 65 B0 4C 8D 45 60 4C 89 E1 BA 56 00 40 00"_sig,
        sSplashPotionItemTarget
    ),
};
} // namespace

ll::Expected<> registerProjectileHooks() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterProjectileHooks() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
