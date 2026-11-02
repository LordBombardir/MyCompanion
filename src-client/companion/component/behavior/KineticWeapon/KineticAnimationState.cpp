#include "companion/component/behavior/KineticWeapon/KineticAnimationState.h"

#include "companion/component/behavior/KineticWeapon/KineticWeaponRuntime.h"
#include "companion/component/types/KineticWeaponComponent.h"
#include "companion/runtime/context/RenderItemContext.h"

#include <mc/entity/components/DealKineticDamageComponent.h>
#include <mc/world/actor/ActorFlags.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/actor/player/PlayerItemInUse.h>
#include <mc/world/item/ItemStack.h>

#include <algorithm>
#include <cmath>

namespace companion {

namespace {

bool matches(ItemStackBase const& a, ItemStackBase const& b) {
    return !a.isNull() && !b.isNull() && a.matchesItem(b) && a.hasSameUserData(b);
}

} // namespace

std::optional<KineticUseMotion>
KineticAnimationState::motion(Actor const& actor, ItemStackBase const* rendered, float frameAlpha) {
    rendered = RenderItemContext::original(rendered);
    if (!isKineticWeaponRuntimeEnabled() || !actor.isPlayer() || actor.mRemoved || !actor.isAlive()
        || !actor.getStatusFlag(ActorFlags::Usingitem) || !std::isfinite(frameAlpha)) {
        return std::nullopt;
    }

    auto const charge = actor.getEntityContext().tryGetComponent<DealKineticDamageComponent>();
    if (!charge) return std::nullopt;

    ItemStack const& held = actor.getCarriedItem();

    auto const config = KineticWeaponComponent::get(held);
    if (!config || held.isNull() || (rendered && !matches(held, *rendered))) return std::nullopt;

    auto const& player = static_cast<Player const&>(actor);
    // Remote use is replicated by actor flags; local use has an authoritative
    // active stack and must not borrow a different hand's or replaced item's pose.
    if (player.isLocalPlayer() && !matches(held, *player.mItemInUse->mItem)) {
        return std::nullopt;
    }

    return KineticUseMotion::sample(
        *config,
        std::max(0.0, static_cast<double>(charge->mTicks) - 1.0 + std::clamp(frameAlpha, 0.0f, 1.0f))
    );
}

} // namespace companion
