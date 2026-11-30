#include "companion/integration/block/BlockActorDataHooks.h"

#include "companion/component/ComponentStorage.h"
#include "companion/component/behavior/Lock/LockBlockData.h"
#include "companion/component/behavior/Lock/LockBlockLoadContext.h"
#include "companion/component/behavior/Profile/ProfileBlockData.h"
#include "companion/component/types/ProfileComponent.h"
#include "companion/component/util/NbtUtils.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/level/block/actor/BlockActor.h>
#include <mc/world/level/block/actor/BlockActorType.h>
#include <mc/world/level/block/actor/SkullBlockActor.h>
#include <mc/world/level/block/actor/VanillaBlockActor.h>

#include <array>
#include <atomic>

namespace companion {
namespace {

void*            sUpdateTarget     = nullptr;
void*            sSkullLoadTarget  = nullptr;
void*            sSkullSaveTarget  = nullptr;
void*            sDestructorTarget = nullptr;
void*            sBaseLoadTarget   = nullptr;
std::atomic_bool sEnabled{false};

} // namespace

LL_STATIC_HOOK(
    BlockActorNetworkComponentsHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sUpdateTarget),
    bool,
    BlockActor&        actor,
    CompoundTag const& data,
    BlockSource&       source,
    Player const*      fromPlayer
) {
    if (!sEnabled) return origin(actor, data, source, fromPlayer);
    LockBlockLoadContext const loadContext(fromPlayer != nullptr);

    bool const result = origin(actor, data, source, fromPlayer);
    if (result && fromPlayer == nullptr && actor.getType() == BlockActorType::Skull) {
        ProfileBlockData::load(actor, data, false);
    }

    return result;
}

// Block-actor network updates can call the base implementation directly,
// bypassing SkullBlockActor::load/save.
LL_AUTO_TYPE_INSTANCE_HOOK(
    VanillaBlockLoadProfileHook,
    ll::memory::HookPriority::Normal,
    VanillaBlockActor,
    &VanillaBlockActor::$load,
    void,
    ILevel&            level,
    CompoundTag const& tag,
    DataLoadHelper&    helper
) {
    origin(level, tag, helper);
    if (getType() != BlockActorType::Skull) {
        return;
    }

    ProfileBlockData::load(*this, tag, false);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    VanillaBlockSaveProfileHook,
    ll::memory::HookPriority::Normal,
    VanillaBlockActor,
    &VanillaBlockActor::$save,
    bool,
    CompoundTag&       tag,
    SaveContext const& context
) {
    bool const result = origin(tag, context);
    if (result) {
        ProfileBlockData::save(*this, tag);
    }

    return result;
}

LL_STATIC_HOOK(
    SkullLoadProfileHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSkullLoadTarget),
    void,
    SkullBlockActor&   actor,
    ILevel&            level,
    CompoundTag const& tag,
    DataLoadHelper&    helper
) {
    origin(actor, level, tag, helper);
    if (sEnabled) ProfileBlockData::load(actor, tag, true);
}

LL_STATIC_HOOK(
    SkullSaveProfileHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sSkullSaveTarget),
    bool,
    SkullBlockActor const& actor,
    CompoundTag&           tag,
    SaveContext const&     context
) {
    bool const result = origin(actor, tag, context);
    if (sEnabled && result) {
        ProfileBlockData::save(actor, tag);
    }

    return result;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    BlockActorSaveComponentsItemHook,
    ll::memory::HookPriority::Normal,
    BlockActor,
    &BlockActor::$saveItemInstanceData,
    bool,
    CompoundTag& tag
) {
    bool const result  = origin(tag);
    bool const profile = ProfileBlockData::saveItemData(*this, tag);
    bool const locked  = LockBlockData::saveItemData(*this, tag);

    return result || profile || locked;
}

LL_STATIC_HOOK(
    BlockActorComponentsDestructorHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sDestructorTarget),
    void,
    BlockActor& actor
) {
    if (sEnabled) {
        ProfileBlockData::set(actor, std::nullopt);
        LockBlockData::set(actor, std::nullopt);
    }

    origin(actor);
}

LL_STATIC_HOOK(
    BlockActorLoadComponentsHook,
    ll::memory::HookPriority::Normal,
    reinterpret_cast<std::uintptr_t>(sBaseLoadTarget),
    void,
    BlockActor&        actor,
    ILevel&            level,
    CompoundTag const& tag,
    DataLoadHelper&    helper
) {
    origin(actor, level, tag, helper);
    if (sEnabled) LockBlockData::load(actor, tag);
}

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for these block-actor load/save, update and destruction entry points.
constexpr std::array kHooks{
    SignatureHook::bind<BlockActorNetworkComponentsHook>(
        "BlockActor::onUpdatePacket",
        "55 41 56 56 57 53 48 83 EC 70 48 8D 6C 24 70 48 C7 45 F8 FE FF FF FF 4D 89 CE 4C 89 C6 48 89 D7"_sig,
        sUpdateTarget
    ),
    SignatureHook::bind<SkullLoadProfileHook>(
        "SkullBlockActor::load",
        "41 56 56 57 53 48 83 EC 38 4C 89 CB 4C 89 C7 48 89 CE 48 8B 05 ?? ?? ?? ?? 48 31 E0 48 89 44 24 30"_sig,
        sSkullLoadTarget
    ),
    SignatureHook::bind<SkullSaveProfileHook>(
        "SkullBlockActor::save",
        "56 57 53 48 81 EC A0 00 00 00 48 89 D6 48 89 CF E8 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ?? 44 0F B6 87 04 01 00 00"_sig,
        sSkullSaveTarget
    ),
    SignatureHook::bind<BlockActorComponentsDestructorHook>(
        "BlockActor::~BlockActor",
        "56 48 83 EC 20 48 89 CE 48 8D 05 ?? ?? ?? ?? 48 89 01 48 8B 49 30 48 85 C9 74 ?? 48 8B 01 48 8B 00 BA 01 00 00 00 FF 15 ?? ?? ?? ??"_sig,
        sDestructorTarget
    ),
    SignatureHook::bind<BlockActorLoadComponentsHook>(
        "BlockActor::load",
        "56 57 53 48 83 EC 40 4C 89 C7 48 89 D6 48 89 CB 48 8B 05 ?? ?? ?? ?? 48 31 E0 48 89 44 24 38 48 83 3D ?? ?? ?? ?? 10 72 ?? 48 8B 05 ?? ?? ?? ??"_sig,
        sBaseLoadTarget
    ),
};
} // namespace

ll::Expected<> registerBlockActorDataHooks() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterBlockActorDataHooks() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    BlockActorSaveComponentsHook,
    ll::memory::HookPriority::Normal,
    BlockActor,
    &BlockActor::$save,
    bool,
    CompoundTag&       tag,
    SaveContext const& context
) {
    bool const result = origin(tag, context);
    if (result) {
        LockBlockData::save(*this, tag);
    }

    return result;
}

} // namespace companion
