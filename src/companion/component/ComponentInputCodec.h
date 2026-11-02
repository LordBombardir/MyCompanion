#pragma once

#include <ll/api/Expected.h>
#include <mc/deps/json/Value.h>
#include <mc/deps/nbt/CompoundTag.h>

#include <string_view>

namespace companion {

// The native /give JSON argument cannot represent NBT numeric widths or typed arrays.
// Carry registered components as SNBT inside JSON; vanilla component arguments remain JSON.
class ComponentInputCodec final {
public:
    static constexpr std::string_view kTransportKey = "mycompanion:component_snbt";

    [[nodiscard]] static Json::Value               encode(CompoundTag const& components);
    [[nodiscard]] static ll::Expected<CompoundTag> decode(Json::Value const& root);
};

} // namespace companion
