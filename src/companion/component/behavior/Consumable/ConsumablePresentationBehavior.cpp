#include "companion/component/behavior/Consumable/ConsumablePresentationBehavior.h"

#include "companion/component/behavior/Consumable/ConsumableBehavior.h"
#include "companion/component/behavior/Consumable/ConsumableSoundBehavior.h"

#include <mc/comprehensive/ParticleType.h>
#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/deps/shared_types/legacy/LevelEvent.h>
#include <mc/deps/shared_types/legacy/actor/ActorLocation.h>
#include <mc/entity/components/ItemInUseComponent.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/actor/player/PlayerItemInUse.h>
#include <mc/world/level/Level.h>

namespace companion {

std::optional<Consumable> ConsumablePresentationBehavior::activeConfig(Player& player) {
    if (!player.isAlive()) return std::nullopt;

    auto const& active = *player.mItemInUse->mItem;
    if (active.isNull()) return std::nullopt;

    auto const timer = player.getEntityContext().tryGetComponent<ItemInUseComponent>();
    if (!timer || timer->mItem->get() != active.mItem.get() || timer->mDuration < 0) return std::nullopt;

    auto const& held = player.getCarriedItem();
    if (held.isNull() || !active.matchesItem(held) || !active.hasSameUserData(held)) return std::nullopt;

    // Charging weapons keep their native use lifecycle and presentation.
    if (!ConsumableBehavior::durationOverride(active, ConsumableBehavior::nativeDuration(active))) return std::nullopt;
    return ConsumableComponent::get(active);
}

bool ConsumablePresentationBehavior::replacesNativeFeed(Player& player) { return activeConfig(player).has_value(); }

void ConsumablePresentationBehavior::tick(Player& player) {
    if (player.isClientSide()) return;

    auto const config = activeConfig(player);
    if (!config) return;

    auto const timer = player.getEntityContext().tryGetComponent<ItemInUseComponent>();
    if (timer->mDuration <= 0) return;

    int const elapsed = config->durationTicks() - timer->mDuration;
    if (elapsed < 7 || elapsed % 4 != 0) return;

    show(player, *player.mItemInUse->mItem, *config, 5);
}

void ConsumablePresentationBehavior::finish(Player& player, ItemStackBase const& source, Consumable const& config) {
    show(player, source, config, 16);
}

void ConsumablePresentationBehavior::show(
    Actor&               actor,
    ItemStackBase const& source,
    Consumable const&    config,
    int                  particleCount
) {
    if (actor.isClientSide()) return;

    auto const owner = actor.getEntityContext().getWeakRef();
    ConsumableSoundBehavior::play(actor, config.mSound, actor.getAttachPos(SharedTypes::Legacy::ActorLocation::Mouth));

    auto const alive = owner.tryUnwrap();
    if (alive && &*alive == &actor && !actor.mRemoved) particles(actor, source, config, particleCount);
}

void ConsumablePresentationBehavior::particles(
    Actor&               actor,
    ItemStackBase const& source,
    Consumable const&    config,
    int                  count
) {
    if (!config.mHasConsumeParticles || source.isNull()) return;
    // The standard legacy item particle carries native id/aux, including after the last
    // item was consumed. Feed cannot do this once the active stack has been cleared.
    using Event = SharedTypes::Legacy::LevelEvent;
    auto const event =
        static_cast<Event>(static_cast<int>(Event::ParticleLegacyEvent) | static_cast<int>(ParticleType::IconCrack));

    auto const position = actor.getAttachPos(SharedTypes::Legacy::ActorLocation::Mouth);
    for (int i = 0; i < count; ++i) {
        actor.getLevel().broadcastLocalEvent(actor.getDimensionBlockSource(), event, position, source.getIdAux());
    }
}

} // namespace companion
