#include "companion/component/behavior/Profile/ProfileBlockData.h"

#include "companion/component/ComponentStorage.h"
#include "companion/component/types/ProfileComponent.h"
#include "companion/component/util/NbtUtils.h"

#include <ll/api/base/Containers.h>

#include <mutex>

namespace companion {

static std::mutex                                          sMutex;
static ll::DenseMap<BlockActor const*, CompoundTagVariant> sProfiles;

void ProfileBlockData::set(BlockActor const& actor, std::optional<CompoundTagVariant> value) {
    std::scoped_lock lock(sMutex);
    if (value) {
        sProfiles.insert_or_assign(&actor, std::move(*value));
    } else {
        sProfiles.erase(&actor);
    }
}

std::optional<CompoundTagVariant> ProfileBlockData::get(BlockActor const* actor) {
    std::scoped_lock lock(sMutex);
    if (auto found = sProfiles.find(actor); found != sProfiles.end()) {
        return found->second;
    }

    return std::nullopt;
}

std::optional<Profile> ProfileBlockData::getProfile(BlockActor const* actor) {
    auto value = get(actor);
    return value ? ProfileComponent::decode(*value) : std::nullopt;
}

void ProfileBlockData::load(BlockActor const& actor, CompoundTag const& tag, bool fullLoad) {
    auto const* profile = nbt::find(tag, TagKey);
    if (!profile) {
        if (auto const* components = nbt::find(tag, ComponentStorage::ComponentsKey);
            components && components->is_object()) {
            profile = nbt::find(components->get<CompoundTag>(), ProfileComponent::Id);
        }
    }

    // Modern player_head blocks can persist the legacy SkullType as -1.
    // The presence of the validated profile, not that legacy field, controls restoration.
    if (profile) {
        auto canonical = ProfileComponent().normalize(*profile);
        set(actor, canonical ? std::optional<CompoundTagVariant>(std::move(*canonical)) : std::nullopt);
    } else if (fullLoad) {
        set(actor, std::nullopt);
    }
}

void ProfileBlockData::save(BlockActor const& actor, CompoundTag& tag) {
    if (auto profile = get(&actor)) {
        tag[TagKey] = std::move(*profile);
    }
}

bool ProfileBlockData::saveItemData(BlockActor const& actor, CompoundTag& tag) {
    auto profile = get(&actor);
    if (!profile) return false;

    CompoundTag components;
    if (auto const* existing = nbt::find(tag, ComponentStorage::ComponentsKey); existing && existing->is_object()) {
        components = existing->get<CompoundTag>();
    }

    components[ProfileComponent::Id] = std::move(*profile);

    tag[ComponentStorage::ComponentsKey] = std::move(components);
    return true;
}

} // namespace companion
