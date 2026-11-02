#pragma once

#include "companion/component/structs/KineticWeapon.h"

#include <mc/deps/ecs/WeakEntityRef.h>

#include <optional>

class EntityContext;
struct KineticDamageSettings;

namespace companion {

// The player start path reads ItemInUse, while flag replication reads the carried
// stack. Keep these sources distinct even when both hands share an Item definition.
class KineticWeaponStartContext final {
public:
    enum class Source { ItemInUse, CarriedItem };

    KineticWeaponStartContext(EntityContext& entity, Source source);
    ~KineticWeaponStartContext();

    KineticWeaponStartContext(KineticWeaponStartContext const&)            = delete;
    KineticWeaponStartContext& operator=(KineticWeaponStartContext const&) = delete;

    [[nodiscard]] static std::optional<KineticWeapon>
    configuration(EntityContext& entity, ::KineticDamageSettings const& baseline);

private:
    EntityContext const*       mEntity;
    WeakEntityRef              mOwner;
    Source                     mSource;
    KineticWeaponStartContext* mPrevious;

    static thread_local KineticWeaponStartContext* mCurrent;
};

} // namespace companion
