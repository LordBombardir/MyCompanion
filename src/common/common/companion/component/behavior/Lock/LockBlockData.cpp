#include "companion/component/behavior/Lock/LockBlockData.h"

#include "companion/component/ComponentStorage.h"
#include "companion/component/behavior/Lock/LockBlockLoadContext.h"
#include "companion/component/types/LockComponent.h"
#include "companion/component/util/NbtUtils.h"

#include <ll/api/base/Containers.h>

#include <mutex>

namespace companion {

static std::mutex sMutex;
// Keep malformed saved locks too: access checks must fail closed for them.
static ll::DenseMap<BlockActor const*, CompoundTagVariant> sLocks;

void LockBlockData::set(BlockActor const& actor, std::optional<CompoundTagVariant> value) {
    std::scoped_lock lock(sMutex);

    if (value) sLocks.insert_or_assign(&actor, std::move(*value));
    else sLocks.erase(&actor);
}

std::optional<CompoundTagVariant> LockBlockData::get(BlockActor const* actor) {
    std::scoped_lock lock(sMutex);

    auto const found = sLocks.find(actor);
    return found != sLocks.end() ? std::optional<CompoundTagVariant>{found->second} : std::nullopt;
}

void LockBlockData::load(BlockActor const& actor, CompoundTag const& tag) {
    if (!LockBlockLoadContext::trusted()) return;

    auto const* value = nbt::find(tag, LockComponent::BlockTag);
    if (!value) {
        if (auto const* components = nbt::find(tag, ComponentStorage::ComponentsKey);
            components && components->is_object()) {
            value = nbt::find(components->get<CompoundTag>(), LockComponent::Id);
        }
    }

    set(actor, value ? std::optional<CompoundTagVariant>{*value} : std::nullopt);
}

void LockBlockData::save(BlockActor const& actor, CompoundTag& tag) {
    if (auto value = get(&actor)) tag[LockComponent::BlockTag] = std::move(*value);
    else tag.mTags.erase(std::string(LockComponent::BlockTag));
}

bool LockBlockData::saveItemData(BlockActor const& actor, CompoundTag& tag) {
    auto value = get(&actor);
    if (!value) return false;

    CompoundTag components;
    if (auto const* existing = nbt::find(tag, ComponentStorage::ComponentsKey); existing && existing->is_object()) {
        components = existing->get<CompoundTag>();
    }

    components[LockComponent::Id]        = *value;
    tag[ComponentStorage::ComponentsKey] = std::move(components);
    tag[LockComponent::BlockTag]         = std::move(*value);
    return true;
}

} // namespace companion
