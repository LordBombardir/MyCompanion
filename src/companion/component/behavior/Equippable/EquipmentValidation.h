#pragma once

#include <ll/api/Expected.h>
#include <mc/world/containers/ContainerEnumName.h>

#include <optional>

class ContainerScreenContext;
class ItemStackBase;

namespace companion {

ll::Expected<> registerEquipmentValidationHooks();
void           unregisterEquipmentValidationHooks();

class EquipmentValidation final {
public:
    // No decision means that the native item restrictions still apply.
    static std::optional<bool> allowsItem(
        ContainerScreenContext const& context,
        ContainerEnumName             name,
        int                           slot,
        ItemStackBase const&          item,
        int                           amount
    );
};

} // namespace companion
