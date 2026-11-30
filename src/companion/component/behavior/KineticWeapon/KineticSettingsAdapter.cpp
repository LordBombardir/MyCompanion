#include "companion/component/behavior/KineticWeapon/KineticSettingsAdapter.h"

#include <ll/api/memory/Signature.h>
#include <mc/deps/shared_types/v1_21_90/item/KineticWeaponItemComponent.h>

#include <bit>
#include <cstddef>
#include <memory>

namespace companion {

namespace {

std::optional<SharedTypes::v1_21_90::KineticEffectConditions>
nativeCondition(std::optional<KineticWeapon::Condition> const& source) {
    if (!source) return std::nullopt;

    SharedTypes::v1_21_90::KineticEffectConditions result{};
    result.mMinSpeed         = source->mMinSpeed;
    result.mMinRelativeSpeed = source->mMinRelativeSpeed;
    result.mMaxDuration      = static_cast<short>(source->mMaxDurationTicks);
    return result;
}

SharedTypes::v1_21_90::KineticWeaponItemComponent sharedSettings(KineticWeapon const& config) {
    SharedTypes::v1_21_90::KineticWeaponItemComponent definition{};
    definition.mDamageConditions    = nativeCondition(config.mDamageConditions);
    definition.mKnockbackConditions = nativeCondition(config.mKnockbackConditions);
    definition.mDismountConditions  = nativeCondition(config.mDismountConditions);
    definition.mDamageMultiplier    = config.mDamageMultiplier;
    // The native constructor copies these bits into an unsigned delay.
    definition.mDelay = std::bit_cast<short>(static_cast<unsigned short>(config.mDelayTicks));
    return definition;
}

std::optional<::KineticDamageSettings>
nativeSettings(SharedTypes::v1_21_90::KineticWeaponItemComponent const& definition) {
    using namespace ll::memory_literals;
    using Construct = ::KineticDamageSettings* (*)(void*, SharedTypes::v1_21_90::KineticWeaponItemComponent const&);
    // TODO: Request MCAPI for the KineticDamageSettings constructor from a shared item definition.
    static auto const construct = reinterpret_cast<Construct>(
        "48 89 C8 C6 41 0C 00 80 7A 0C 01 75 ?? F3 0F 10 02 F3 0F 11 00 F3 0F 10 42 04"_sig.resolve()
    );
    if (!construct) return std::nullopt;

    alignas(::KineticDamageSettings) std::byte storage[sizeof(::KineticDamageSettings)];
    auto const destroy = [](::KineticDamageSettings* settings) { std::destroy_at(settings); };
    std::unique_ptr<::KineticDamageSettings, decltype(destroy)> const settings(construct(storage, definition), destroy);
    return *settings;
}

} // namespace

std::optional<::KineticDamageSettings> KineticSettingsAdapter::create(KineticWeapon const& config) {
    auto definition = sharedSettings(config);
    // Shared-schema default construction in client26.51.1 at 0x250880C:
    // reach [0, 3], no creative override, zero margin/modifier, multiplier 1.
    definition.mReach = SharedTypes::FloatRange{0.0f, 3.0f};
    return nativeSettings(definition);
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
    return nativeSettings(definition);
}

} // namespace companion
