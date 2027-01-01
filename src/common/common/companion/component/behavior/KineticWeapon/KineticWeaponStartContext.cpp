#include "companion/component/behavior/KineticWeapon/KineticWeaponStartContext.h"
#include "companion/component/behavior/KineticWeapon/KineticWeaponUseContext.h"

#include "companion/component/types/KineticWeaponComponent.h"

#include <mc/deps/core/string/HashedString.h>
#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/world/actor/Actor.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/components/KineticWeaponItemComponent.h>

namespace companion {

thread_local KineticWeaponStartContext* KineticWeaponStartContext::mCurrent = nullptr;

KineticWeaponStartContext::KineticWeaponStartContext(EntityContext& entity, Source source)
: mEntity(&entity),
  mOwner(entity.getWeakRef()),
  mSource(source),
  mPrevious(mCurrent) {
    mCurrent = this;
}

KineticWeaponStartContext::~KineticWeaponStartContext() { mCurrent = mPrevious; }

std::optional<KineticWeapon>
KineticWeaponStartContext::configuration(EntityContext& entity, ::KineticDamageSettings const& baseline) {
    auto* actor = Actor::tryGetFromEntity(entity, false);
    if (!actor || actor->mRemoved) return std::nullopt;

    if (actor->isPlayer() && KineticWeaponUseContext::hand(static_cast<Player const*>(actor)) == HandSlot::Offhand) {
        return std::nullopt;
    }

    Source source = Source::CarriedItem;
    for (auto* context = mCurrent; context; context = context->mPrevious) {
        if (context->mEntity == &entity) {
            auto owner = context->mOwner.tryUnwrap();
            if (!owner || &*owner != actor || owner->mRemoved) return std::nullopt;

            source = context->mSource;
            break;
        }
    }

    auto const owner = entity.getWeakRef();

    ItemStackBase const* stack;
    if (source == Source::ItemInUse) {
        if (!actor->isPlayer()) {
            return std::nullopt;
        }

        stack = &*static_cast<Player&>(*actor).mItemInUse->mItem;
    } else {
        stack = &actor->getCarriedItem();
    }

    auto alive = owner.tryUnwrap();
    if (!alive || &*alive != actor || alive->mRemoved || stack->isNull() || !stack->mItem) return std::nullopt;

    auto config = KineticWeaponComponent::get(*stack);
    if (!config) return std::nullopt;

    auto const* native = static_cast<::KineticWeaponItemComponent const*>(
        stack->mItem->getComponent(HashedString{"minecraft:kinetic_weapon"})
    );

    // Only adapt the settings of the exact native weapon being started. A nested
    // call for another definition must not inherit this stack's configuration.
    if (!native || &native->mSettings.get() != &baseline) return std::nullopt;
    return config;
}

} // namespace companion
