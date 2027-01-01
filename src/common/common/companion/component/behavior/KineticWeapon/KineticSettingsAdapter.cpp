#include "companion/component/behavior/KineticWeapon/KineticSettingsAdapter.h"

#include <mc/deps/shared_types/v1_21_90/item/KineticWeaponItemComponent.h>

#include <bit>

namespace companion {

static std::optional<SharedTypes::v1_21_90::KineticEffectConditions>
nativeCondition(std::optional<KineticWeapon::Condition> const& source) {
    if (!source) return std::nullopt;

    SharedTypes::v1_21_90::KineticEffectConditions result{};
    result.mMinSpeed         = source->mMinSpeed;
    result.mMinRelativeSpeed = source->mMinRelativeSpeed;
    result.mMaxDuration      = static_cast<short>(source->mMaxDurationTicks);
    return result;
}

static SharedTypes::v1_21_90::KineticWeaponItemComponent sharedSettings(KineticWeapon const& config) {
    SharedTypes::v1_21_90::KineticWeaponItemComponent definition{};
    definition.mDamageConditions    = nativeCondition(config.mDamageConditions);
    definition.mKnockbackConditions = nativeCondition(config.mKnockbackConditions);
    definition.mDismountConditions  = nativeCondition(config.mDismountConditions);
    definition.mDamageMultiplier    = config.mDamageMultiplier;
    // The native constructor copies these bits into an unsigned delay.
    definition.mDelay = std::bit_cast<short>(static_cast<unsigned short>(config.mDelayTicks));
    return definition;
}

std::optional<::KineticDamageSettings> KineticSettingsAdapter::create(KineticWeapon const& config) {
    auto definition = sharedSettings(config);
    // Shared-schema default construction in client26.51.1 at 0x250880C:
    // reach [0, 3], no creative override, zero margin/modifier, multiplier 1.
    definition.mReach = SharedTypes::FloatRange{0.0f, 3.0f};
    return ::KineticDamageSettings(definition);
}

std::optional<::KineticDamageSettings>
KineticSettingsAdapter::create(KineticWeapon const& config, ::KineticDamageSettings const& baseline) {
    auto definition            = sharedSettings(config);
    definition.mReach          = baseline.mReach.get();
    definition.mCreativeReach  = baseline.mCreativeReach.get();
    definition.mHitboxMargin   = baseline.mHitboxMargin;
    definition.mDamageModifier = baseline.mDamageModifier;
    // The native constructor converts its typed wire definition into the internal
    // condition layout. No access to the SDK's unknown condition fields is needed.
    return ::KineticDamageSettings(definition);
}

} // namespace companion
