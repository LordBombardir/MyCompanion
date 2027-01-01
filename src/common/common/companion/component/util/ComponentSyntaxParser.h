#pragma once

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTag.h>

#include <cstddef>
#include <optional>
#include <string_view>

namespace companion {

// Shared parser for Minecraft command component lists: [key=value,!removed,...] or key=value,!removed,...
class ComponentSyntaxParser final {
public:
    ComponentSyntaxParser() = delete;

    [[nodiscard]] static ll::Expected<CompoundTag> parseBracketList(std::string_view input);

    [[nodiscard]] static std::optional<std::size_t> findMatchingBracket(std::string_view text, std::size_t openPos);
};

} // namespace companion
