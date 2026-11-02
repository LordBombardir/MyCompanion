#include "companion/component/behavior/DeathProtection/DeathProtectionBehavior.h"
#include "companion/component/behavior/DeathProtection/DeathProtectionVisual.h"

#include "companion/component/behavior/Consumable/ConsumeEffectBehavior.h"
#include "companion/component/types/DeathProtectionComponent.h"

#include <mc/deps/shared_types/legacy/LevelEvent.h>
#include <mc/world/actor/ActorDamageSource.h>
#include <mc/world/actor/ActorEvent.h>
#include <mc/world/actor/Mob.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/attribute/AttributeBuff.h>
#include <mc/world/attribute/AttributeInstance.h>
#include <mc/world/attribute/MutableAttributeWithContext.h>
#include <mc/world/attribute/SharedAttributes.h>
#include <mc/world/inventory/transaction/InventoryTransactionManager.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/Level.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <string_view>
#include <utility>

namespace companion {

namespace {

class ProtectionBuff final : public AttributeBuff {
public:
    explicit ProtectionBuff(float amount) : AttributeBuff(amount, 2, AttributeBuffType::TotemOfUndying) {}

    [[nodiscard]] bool isInstantaneous() const override { return true; }
    [[nodiscard]] bool isSerializable() const override { return false; }
};

struct ProtectionChoice {
    ItemStack       mItem;
    DeathProtection mProtection;
    bool            mOffhand;
};

bool isNativeTotem(ItemStack const& item) {
    auto const name = item.getRawNameId();

    std::string_view id(name);
    if (id.starts_with("minecraft:")) id.remove_prefix(10);

    return id == "totem_of_undying";
}

std::optional<ProtectionChoice> selectProtection(Mob const& mob) {
    // Bedrock checks offhand first, including an ordinary vanilla totem before
    // a custom protector in the main hand. A component on a totem overrides it.
    for (bool offhand : {true, false}) {
        auto const& item = offhand ? mob.getOffhandSlot() : mob.getCarriedItem();
        if (item.isNull() || !item.mItem || item.mCount <= 0) continue;
        if (auto protection = DeathProtectionComponent::get(item)) {
            return ProtectionChoice{ItemStack(item), std::move(*protection), offhand};
        }
        if (isNativeTotem(item)) return std::nullopt;
    }

    return std::nullopt;
}

} // namespace

DeathProtectionResult DeathProtectionBehavior::tryProtect(Mob& mob, ActorDamageSource const& source) {
    using Cause = SharedTypes::Legacy::ActorDamageCause;
    if (mob.isClientSide() || source.mCause == Cause::Void || source.mCause == Cause::SelfDestruct) return {};

    auto choice = selectProtection(mob);
    if (!choice) return {};

    auto health = mob.getMutableAttribute(SharedAttributes::HEALTH());

    auto* instance = health.mInstance->mPtr;
    if (!instance || !health.mContext->mAttributeMap || !std::isfinite(instance->mCurrentValue)) {
        return {true, std::nullopt};
    }

    // Match the native totem's instantaneous buff and return its actual result
    // to HealthAttributeDelegate; writing health directly would skip its delegate.
    auto changed = instance->addBuff(ProtectionBuff{1.0f - instance->mCurrentValue}, health.mContext);
    if (!changed) return {true, std::nullopt};

    float const restoredHealth = instance->mCurrentValue;

    ItemStack remaining(choice->mItem);
    remaining.remove(1);

    if (choice->mOffhand) mob.setOffhandSlot(remaining);
    else mob.setCarriedItem(remaining);

    if (mob.isPlayer()) {
        // Match Player::consumeTotem: record automatic consumption as a server
        // action as well as writing the slot, so later client balances agree.
        static_cast<Player&>(mob).mTransactionManager->_createServerSideAction(choice->mItem, remaining);
    }

    ConsumeEffectBehavior::apply(mob, choice->mProtection.mDeathEffects);
    // The outer health delegate still has its pre-protection value and adds our
    // returned delta before committing it. Include instant health changes from
    // the effects, otherwise that later commit would overwrite them with one.
    double const finalChange = static_cast<double>(*changed) + instance->mCurrentValue - restoredHealth;

    changed = static_cast<float>(std::clamp(
        finalChange,
        -static_cast<double>(std::numeric_limits<float>::max()),
        static_cast<double>(std::numeric_limits<float>::max())
    ));

    mob.setFallDistance(0.0f);
    auto& level = mob.getLevel();

    auto const visual =
        DeathProtectionVisual{choice->mItem.getId(), static_cast<std::uint16_t>(choice->mItem.getAuxValue())};

    level.broadcastActorEvent(mob, ActorEvent::TalismanActivate, visual.encode(), std::nullopt);
    level.broadcastLocalEvent(
        mob.getDimensionBlockSource(),
        SharedTypes::Legacy::LevelEvent::SoundTotemUsed,
        mob.getPosition(),
        0
    );

    return {true, changed};
}

} // namespace companion
