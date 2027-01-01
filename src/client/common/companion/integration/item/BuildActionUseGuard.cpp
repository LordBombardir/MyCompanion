#include "companion/integration/item/BuildActionUseGuard.h"

#include "companion/Main.h"
#include "companion/component/ComponentStorage.h"
#include "companion/component/types/ConsumableComponent.h"
#include "companion/component/types/EquippableComponent.h"
#include "companion/component/types/KineticWeaponComponent.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/gamemode/GameMode.h>
#include <mc/world/item/ItemStack.h>

#include <array>
#include <cstdint>

class BuildActionIntention;
class HitResult;
class IClientInstance;

namespace companion {

using ll::memory_literals::operator""_sig;

static void*             sBuildActionTarget    = nullptr;
static thread_local int  sBuildActionDepth     = 0;
static thread_local bool sSuppressPostBuildUse = false;

struct BuildActionScope {
    bool mPreviousSuppress;

    BuildActionScope() : mPreviousSuppress(sSuppressPostBuildUse) {
        ++sBuildActionDepth;
        sSuppressPostBuildUse = false;
    }

    ~BuildActionScope() {
        sSuppressPostBuildUse = mPreviousSuppress;
        --sBuildActionDepth;
    }

    BuildActionScope(BuildActionScope const&)            = delete;
    BuildActionScope& operator=(BuildActionScope const&) = delete;
};

static bool hasCustomUseComponent(ItemStack const& item) {
    return ComponentStorage::has(item, EquippableComponent::Id) || ComponentStorage::has(item, ConsumableComponent::Id)
        || ComponentStorage::has(item, KineticWeaponComponent::Id);
}

LL_STATIC_HOOK(
    ClientBuildActionHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sBuildActionTarget),
    bool,
    IClientInstance&      client,
    BuildActionIntention& intention,
    HitResult const&      hitResult,
    HitResult const&      liquidHitResult
) {
    BuildActionScope const scope;

    return origin(client, intention, hitResult, liquidHitResult);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    GameModeBuildBlockHook,
    ll::memory::HookPriority::Normal,
    GameMode,
    &GameMode::$buildBlock,
    bool,
    BlockPos const& pos,
    uchar           face,
    HandSlot        handSlot,
    bool const      isSimTick
) {
    bool const built = origin(pos, face, handSlot, isSimTick);
    if (built && sBuildActionDepth > 0 && !isSimTick) {
        sSuppressPostBuildUse = true;
    }

    return built;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    GameModeBaseUseItemHook,
    ll::memory::HookPriority::Normal,
    GameMode,
    &GameMode::baseUseItem,
    bool,
    ItemStack const& item,
    HandSlot         handSlot
) {
    if (sBuildActionDepth > 0 && sSuppressPostBuildUse && hasCustomUseComponent(item)) {
        sSuppressPostBuildUse = false;
        return false;
    }

    return origin(item, handSlot);
}

// TODO: Request MCAPI for ClientInputCallbacks::handleBuildAction.
static constexpr std::array BuildActionHooks{SignatureHook::bind<ClientBuildActionHook>(
    "ClientInputCallbacks::handleBuildAction",
    "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC A8 01 00 00 48 8D AC 24 80 00 00 00 44 0F 29 85 10 01 00 00 0F 29 BD 00 01 00 00 0F 29 B5 F0 00 00 00 48 C7 85 E8 00 00 00 FE FF FF FF 4C 89 8D A8 00 00 00"_sig,
    sBuildActionTarget
)};

ll::Expected<> registerBuildActionUseGuard() { return installSignatureHooks(BuildActionHooks); }

void unregisterBuildActionUseGuard() {
    if (!removeSignatureHooks(BuildActionHooks)) {
        Main::getInstance().getSelf().getLogger().warn("Could not remove build action use guard hooks");
    }
}

} // namespace companion
