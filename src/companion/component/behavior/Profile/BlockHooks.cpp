#include "companion/component/ComponentStorage.h"
#include "companion/component/behavior/Profile/ProfileBlockData.h"
#include "companion/component/types/ProfileComponent.h"
#include "companion/component/util/NbtUtils.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/level/block/actor/BlockActor.h>
#include <mc/world/level/block/actor/BlockActorType.h>
#include <mc/world/level/block/actor/SkullBlockActor.h>
#include <mc/world/level/block/actor/VanillaBlockActor.h>

namespace companion {

LL_AUTO_TYPE_INSTANCE_HOOK(
    BlockActorNetworkProfileHook,
    ll::memory::HookPriority::Normal,
    BlockActor,
    &BlockActor::onUpdatePacket,
    bool,
    CompoundTag const& data,
    BlockSource&       source,
    Player const*      fromPlayer
) {
    bool const result = origin(data, source, fromPlayer);
    if (result && fromPlayer == nullptr && getType() == BlockActorType::Skull) {
        ProfileBlockData::load(*this, data, false);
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

LL_AUTO_TYPE_INSTANCE_HOOK(
    SkullLoadProfileHook,
    ll::memory::HookPriority::Normal,
    SkullBlockActor,
    &SkullBlockActor::$load,
    void,
    ILevel&            level,
    CompoundTag const& tag,
    DataLoadHelper&    helper
) {
    origin(level, tag, helper);

    ProfileBlockData::load(*this, tag, true);
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    SkullSaveProfileHook,
    ll::memory::HookPriority::Normal,
    SkullBlockActor,
    &SkullBlockActor::$save,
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

LL_AUTO_TYPE_INSTANCE_HOOK(
    BlockActorSaveProfileItemHook,
    ll::memory::HookPriority::Normal,
    BlockActor,
    &BlockActor::$saveItemInstanceData,
    bool,
    CompoundTag& tag
) {
    bool const result = origin(tag);
    if (auto profile = ProfileBlockData::get(this)) {
        auto* components = nbt::find(tag, ComponentStorage::kComponentsKey);

        CompoundTag all;
        if (components && components->is_object()) {
            all = components->get<CompoundTag>();
        }

        all[ProfileComponent::kId] = std::move(*profile);

        tag[ComponentStorage::kComponentsKey] = std::move(all);
        return true;
    }

    return result;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    BlockActorProfileDestructorHook,
    ll::memory::HookPriority::Normal,
    BlockActor,
    &BlockActor::$dtor,
    void
) {
    ProfileBlockData::set(*this, std::nullopt);
    origin();
}

} // namespace companion
