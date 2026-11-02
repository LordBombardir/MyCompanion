#include "companion/component/behavior/KineticWeapon/KineticWeaponRuntime.h"

#include "companion/component/behavior/KineticWeapon/KineticContactContext.h"
#include "companion/component/behavior/KineticWeapon/KineticSettingsAdapter.h"
#include "companion/component/behavior/KineticWeapon/KineticSoundAttempt.h"
#include "companion/component/behavior/KineticWeapon/KineticSoundBehavior.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponBehavior.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponStartContext.h"
#include "companion/component/behavior/KineticWeapon/OwnedKineticCharges.h"

#include <ll/api/memory/Hook.h>
#include <ll/api/memory/Signature.h>
#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/entity/components/DealKineticDamageComponent.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/Mob.h>

#include <atomic>
#include <cstdint>

namespace companion {

namespace {

void* sStartTarget = nullptr;
#ifdef LL_PLAT_C
void* sUpdateTarget = nullptr;
#endif
void*            sContactTarget = nullptr;
bool             sStartHooked   = false;
bool             sUpdateHooked  = false;
bool             sContactHooked = false;
std::atomic_bool sEnabled{false};

} // namespace

LL_STATIC_HOOK(
    StartDealingKineticDamageHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sStartTarget),
    void,
    EntityContext&                 entity,
    ::KineticDamageSettings const& settings
) {
    OwnedKineticCharges::forget(entity);
    if (sEnabled) {
        if (auto config = KineticWeaponStartContext::configuration(entity, settings)) {
            auto const owner   = entity.getWeakRef();
            auto const adapted = KineticSettingsAdapter::create(*config, settings);

            std::optional<KineticSoundAttempt> sound;
            if (auto* actor = Actor::tryGetFromEntity(entity, false)) {
                sound.emplace(*actor, config->mSound);
            }

            origin(entity, adapted);
            OwnedKineticCharges::remember(owner);

            if (!sEnabled) (void)OwnedKineticCharges::clear();
            if (sound) sound->finish();

            return;
        }
    }

    origin(entity, settings);
}

#ifdef LL_PLAT_C
LL_STATIC_HOOK(
    UpdateKineticDamageFromFlagsHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sUpdateTarget),
    void,
    Actor& actor
) {
    auto const owner = actor.getEntityContext().getWeakRef();

    KineticWeaponStartContext const context(actor.getEntityContext(), KineticWeaponStartContext::Source::CarriedItem);
    origin(actor);

    auto alive = owner.tryUnwrap();
    if (alive && &*alive == &actor && !alive->mRemoved) {
        KineticWeaponBehavior::afterClientFlagUpdate(actor);
    }
}
#endif

LL_STATIC_HOOK(
    KineticDamageContactHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sContactTarget),
    void,
    Mob&                        owner,
    ActorUniqueID const&        target,
    DealKineticDamageComponent& component
) {
    if (!sEnabled) {
        origin(owner, target, component);
        return;
    }

    KineticSoundAttempt sound(owner, KineticContactContext::hitSound(owner, component));
    origin(owner, target, component);

    sound.finish();
}

bool isKineticWeaponRuntimeEnabled() { return sEnabled; }

bool startKineticWeaponFallback(EntityContext& entity, KineticWeapon const& config) {
    if (!sEnabled) return false;

    auto const owner    = entity.getWeakRef();
    auto const settings = KineticSettingsAdapter::create(config);

    std::optional<KineticSoundAttempt> sound;
    if (auto* actor = Actor::tryGetFromEntity(entity, false)) {
        sound.emplace(*actor, config.mSound);
    }

    OwnedKineticCharges::forget(entity);
    StartDealingKineticDamageHook::origin(entity, settings);
    OwnedKineticCharges::remember(owner);

    if (!sEnabled) (void)OwnedKineticCharges::clear();
    if (sound) sound->finish();

    return true;
}

ll::Expected<> enableKineticWeaponRuntime() {
    if (sEnabled) return {};
    if (!OwnedKineticCharges::clear()) return ll::makeStringError("Could not finish previous kinetic charges");

    // A failed unhook leaves a native fallback installed. Do not register a
    // second detour over it on the next enable attempt.
    if (sStartHooked || sUpdateHooked || sContactHooked) {
        disableKineticWeaponRuntime();
        if (sStartHooked || sUpdateHooked || sContactHooked) {
            return ll::makeStringError("Kinetic damage hooks could not be removed");
        }
    }

    using namespace ll::memory_literals;

    // Client 26.51.1: start 0x326D580, flag update 0x326D6A0, contact 0x326DA60.
    // BDS 26.51.1: start 0x2F4E2D0, contact 0x2F4E4E0. The server has no
    // client flag updater; start/contact retain the same instructions and ABI.
    // All signatures include whole native instructions.
    // clang-format off
    sStartTarget = "56 57 53 48 83 EC 40 48 89 D6 48 8B 41 08 8B 59 10 48 89 C1 BA FE 6D 00 6B E8 ?? ?? ?? ?? 48 89 C7"_sig.resolve();
#ifdef LL_PLAT_C
    sUpdateTarget = "55 56 57 53 48 83 EC 48 48 8D 6C 24 40 48 C7 45 00 FE FF FF FF 48 89 CF 48 8B 89 D8 01 00 00"_sig.resolve();
#endif
    sContactTarget = "41 56 56 57 55 53 48 83 EC 50 4C 89 C3 48 89 D7 48 89 CE 48 8B 05 ?? ?? ?? ?? 48 31 E0 48 89 44 24 48 49 8B 40 58"_sig.resolve();
    // clang-format on
    if (
        !sStartTarget || !sContactTarget
#ifdef LL_PLAT_C
        || !sUpdateTarget
#endif
    ) {
        return ll::makeStringError("Kinetic damage start/update/contact signature not found");
    }

    if (StartDealingKineticDamageHook::hook() != 0) {
        return ll::makeStringError("Failed to hook kinetic damage start");
    }

    sStartHooked = true;
#ifdef LL_PLAT_C
    if (UpdateKineticDamageFromFlagsHook::hook() != 0) {
        disableKineticWeaponRuntime();
        return ll::makeStringError("Failed to hook kinetic damage flag update");
    }

    sUpdateHooked = true;
#endif
    if (KineticDamageContactHook::hook() != 0) {
        disableKineticWeaponRuntime();
        return ll::makeStringError("Failed to hook kinetic damage contact");
    }

    sContactHooked = true;
    sEnabled       = true;
    return {};
}

void disableKineticWeaponRuntime() {
    sEnabled = false;
    (void)OwnedKineticCharges::clear();

    if (sContactHooked && KineticDamageContactHook::unhook()) sContactHooked = false;
#ifdef LL_PLAT_C
    if (sUpdateHooked && UpdateKineticDamageFromFlagsHook::unhook()) sUpdateHooked = false;
#endif
    if (sStartHooked && StartDealingKineticDamageHook::unhook()) sStartHooked = false;
}

} // namespace companion
