#pragma once

#include "companion/component/structs/KineticWeapon.h"

#include <mc/entity/components/KineticDamageSettings.h>

namespace companion {

class KineticSettingsAdapter final {
public:
    // Native shared-schema defaults for items without a kinetic definition.
    [[nodiscard]] static std::optional<::KineticDamageSettings> create(KineticWeapon const& config);

    // config has passed KineticWeapon::parse. Reach, margin and the native damage
    // modifier belong to the underlying weapon and are supplied by its baseline.
    [[nodiscard]] static std::optional<::KineticDamageSettings>
    create(KineticWeapon const& config, ::KineticDamageSettings const& baseline);
};

} // namespace companion
