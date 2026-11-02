#include "companion/component/behavior/Lock/LockPlacementContext.h"

#include "companion/component/ComponentStorage.h"
#include "companion/component/behavior/Container/ContainerItemData.h"
#include "companion/component/behavior/Lock/LockBehavior.h"
#include "companion/component/behavior/Lock/LockBlockData.h"
#include "companion/component/behavior/Lock/LockBlockLoadContext.h"
#include "companion/component/types/LockComponent.h"

#include <mc/world/level/BlockSource.h>
#include <mc/world/level/block/actor/BlockActor.h>
#include <mc/world/level/block/actor/component/IVanillaMainBlockActorComponent.h>

namespace companion {

LockPlacementContext::LockPlacementContext(ItemStackBase const& item) {
    auto const* value = ComponentStorage::get(item, LockComponent::kId);
    if (!value) value = ContainerItemData::get(item, LockComponent::kBlockTag);

    if (value) mLock = *value;
}

void LockPlacementContext::finish(BlockSource& source, BlockPos const& position) const {
    if (!LockBlockLoadContext::trusted()) return;

    auto* actor = source.getBlockEntity(position);
    if (!actor || !LockBehavior::isContainer(*actor)) return;

    bool const changed = mLock.has_value() || LockBlockData::get(actor).has_value();

    LockBlockData::set(*actor, mLock);
    if (changed) {
        if (auto* component = actor->_getMainComponent()) {
            component->setChanged();
            component->onChanged(source);
        }
    }
}

} // namespace companion
