#include "companion/component/ComponentStorage.h"
#include "companion/component/behavior/Profile/ProfileBehavior.h"
#include "companion/component/behavior/Profile/ProfileBlockData.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStackBase.h>
#include <mc/world/level/BlockSource.h>
#include <mc/world/level/block/actor/BlockActor.h>
#include <mc/world/level/block/actor/BlockActorType.h>
#include <mc/world/level/block/actor/SkullBlockActor.h>

namespace companion {

// SkullItem inlines its placement-position calculation. This native callback
// receives the final position and runs before the source item is consumed.
LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemPlaceProfileBlockDataHook,
    ll::memory::HookPriority::Normal,
    Item,
    &Item::updateCustomBlockEntityTag,
    void,
    BlockSource&    source,
    ItemStackBase&  item,
    BlockPos const& position
) {
    bool const playerHead = ProfileBehavior::isPlayerHead(item);

    std::optional<CompoundTagVariant> profile;
    if (playerHead) {
        if (auto const* value = ComponentStorage::get(item, "profile")) {
            profile = *value;
        }
    }

    origin(source, item, position);
    if (playerHead) {
        auto* actor = source.getBlockEntity(position);
        if (actor && actor->getType() == BlockActorType::Skull) {
            ProfileBlockData::set(*actor, std::move(profile));
            static_cast<SkullBlockActor*>(actor)->setChanged();
            static_cast<SkullBlockActor*>(actor)->onChanged(source);
        }
    }
}

} // namespace companion
