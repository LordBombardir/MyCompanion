#include "companion/component/behavior/Consumable/ConsumableFoxBehavior.h"

#include "companion/component/behavior/Consumable/ConsumablePresentationBehavior.h"
#include "companion/component/behavior/Consumable/ConsumeEffectBehavior.h"
#include "companion/component/behavior/Food/FoodContext.h"
#include "companion/component/types/FoodComponent.h"

#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/entity/components/SynchedActorDataComponent.h>
#include <mc/network/packet/MobEquipmentPacket.h>
#include <mc/world/actor/ActorDataIDs.h>
#include <mc/world/actor/ActorType.h>
#include <mc/world/actor/Mob.h>
#include <mc/world/actor/ai/goal/EatCarriedItemGoal.h>
#include <mc/world/actor/provider/SynchedActorDataAccess.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/dimension/Dimension.h>

namespace companion {

static constexpr ushort EatingCounterId = static_cast<ushort>(ActorDataIDs::EatingCounter);
// EatCarriedItemGoal::tick (26.51.1) finishes at counter >= 41 and feeds every 5 ticks.
// consume_seconds describes player use; fox chewing retains its native cadence.
static constexpr int ChewTicks = 41;

static bool setEatingCounter(Mob& mob, int value) {
    // The SDK declares wrapper::set<T> without exporting its instantiations.
    // Use its typed data item and the same dirty bit as the native goal instead.
    auto& data  = mob.mEntityData->mData.get()->mData;
    auto& items = *data->mItemsArray;
    if (EatingCounterId >= items.size() || !items[EatingCounterId]) return false;

    auto current = items[EatingCounterId]->getData<int>();
    if (!current) return false;

    if (*current != value) {
        *current = value;
        data->mDirtyFlags->set(EatingCounterId);
    }

    return true;
}

static std::optional<Consumable> configFor(Mob& mob) {
    if (mob.isClientSide() || mob.mRemoved || !mob.isAlive() || mob.getEntityTypeId() != ActorType::Fox) {
        return std::nullopt;
    }

    auto const& item = mob.getCarriedItem();
    if (item.isNull() || !item.mItem || !FoodComponent::get(item)) return std::nullopt;

    return ConsumableComponent::get(item);
}

// Native use/effect callbacks may re-enter a goal. Only the outer tick may consume.
class ConsumableFoxTickScope final {
public:
    explicit ConsumableFoxTickScope(Mob& mob) : mMob(mob), mPrevious(mCurrent) { mCurrent = this; }
    ~ConsumableFoxTickScope() { mCurrent = mPrevious; }

    [[nodiscard]] static bool contains(Mob const& mob) {
        for (auto* scope = mCurrent; scope; scope = scope->mPrevious) {
            if (&scope->mMob == &mob) return true;
        }

        return false;
    }

    ConsumableFoxTickScope(ConsumableFoxTickScope const&)            = delete;
    ConsumableFoxTickScope& operator=(ConsumableFoxTickScope const&) = delete;

private:
    Mob&                                        mMob;
    ConsumableFoxTickScope*                     mPrevious;
    static thread_local ConsumableFoxTickScope* mCurrent;
};

thread_local ConsumableFoxTickScope* ConsumableFoxTickScope::mCurrent = nullptr;

static bool sameStack(ItemStackBase const& source, ItemStackBase const& current) {
    return !current.isNull() && source.mCount == current.mCount && source.matchesItem(current)
        && source.hasSameUserData(current);
}

std::optional<bool> ConsumableFoxBehavior::canUse(EatCarriedItemGoal& goal) {
    Mob& mob = goal.mMob;
    if (!configFor(mob)) return std::nullopt;

    // The native predicate only tests isFood before incrementing this counter.
    // Keep the goal's configured delay and its native start/stop resets.
    return ++goal.mStartDelayCounter >= goal.mStartDelay;
}

std::optional<bool> ConsumableFoxBehavior::canContinue(Mob& mob) {
    if (!configFor(mob)) return std::nullopt;
    return true;
}

bool ConsumableFoxBehavior::tick(Mob& mob) {
    if (ConsumableFoxTickScope::contains(mob)) return true;

    auto const config = configFor(mob);
    if (!config) return false;

    ConsumableFoxTickScope const scope(mob);

    auto const  owner       = mob.getEntityContext().getWeakRef();
    auto const* level       = &mob.getLevel();
    auto const  dimensionId = mob.getDimensionId();

    auto alive = [&] {
        auto const actor = owner.tryUnwrap();
        return actor && &*actor == &mob && !mob.mRemoved && mob.isAlive() && &mob.getLevel() == level
            && mob.getDimensionId() == dimensionId;
    };

    if (!mob.getStatusFlag(ActorFlags::Eating)) {
        SynchedActorDataAccess::setActorFlag(mob.getEntityContext(), ActorFlags::Eating, true);
        return true;
    }

    int const counter = mob.mEntityData->getInt(EatingCounterId);

    ItemStack const source(mob.getCarriedItem());
    if (counter < ChewTicks) {
        // Advance before presentation callbacks so re-entry cannot repeat a frame.
        if (!setEatingCounter(mob, counter < 0 ? 0 : counter + 1)) return true;
        if (counter >= 0 && counter % 5 == 0) ConsumablePresentationBehavior::show(mob, source, *config, 5);
        return true;
    }

    if (!setEatingCounter(mob, 0)) return true;

    SynchedActorDataAccess::setActorFlag(mob.getEntityContext(), ActorFlags::Eating, false);
    ItemStack remaining(source);

    Item const* remainder{};
    {
        FoodContext const context(source);

        if (auto* native = source.mItem->getFood()) {
            remainder = native->eatItem(remaining, mob, mob.getLevel());
        } else {
            mob.useItem(remaining, ItemUseMethod::Eat, true);
        }
    }

    if (!alive() || !sameStack(source, mob.getCarriedItem()) || remaining.mCount >= source.mCount) return true;

    // Match the native goal: hold the remainder when empty, otherwise drop it.
    std::optional<ItemStack> dropped;
    if (remainder) {
        ItemStack result;
        result.reinit(*remainder, 1, 0);

        if (remaining.isNull()) remaining = result;
        else dropped.emplace(result);
    }

    mob.setCarriedItem(remaining);
    if (!alive()) return true;

    MobEquipmentPacket packet(
        MobEquipmentPacketPayload{mob.getRuntimeID(), mob.getCarriedItem(), 0, 0, ContainerID::Inventory}
    );
    mob.getDimension().sendPacketForEntity(mob, packet, nullptr);

    if (!alive()) return true;
    if (dropped) mob.drop(*dropped, false);
    if (!alive()) return true;

    ConsumablePresentationBehavior::show(mob, source, *config, 16);
    if (alive()) ConsumeEffectBehavior::apply(mob, config->mOnConsumeEffects);
    return true;
}

} // namespace companion
