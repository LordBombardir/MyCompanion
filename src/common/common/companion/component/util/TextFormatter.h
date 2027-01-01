#pragma once

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace companion {

// Java text components -> Bedrock "§"-formatted strings.
class TextFormatter final {
public:
    TextFormatter() = delete;

    using TranslationResolver = std::function<
        std::string(std::string const&, std::vector<std::string> const&, std::optional<std::string> const&)>;

    // Validates a Java text component: a string, a compound ({text|translate|keybind, color, bold, ..., extra})
    // or a list of text components.
    [[nodiscard]] static ll::Expected<> validate(CompoundTagVariant const& component, std::string_view what);

    // Flattens a Java text component into a Bedrock string with "§" formatting codes.
    // Named colors map to §0-§f; hex colors map to the nearest color of the Bedrock palette.
    // bold/italic/obfuscated -> §l/§o/§k; underlined/strikethrough are dropped.
    [[nodiscard]] static std::string toLegacy(CompoundTagVariant const& component);

    // Client callers may resolve translation keys in the current locale; stored item NBT stays unchanged.
    [[nodiscard]] static std::string
    toLegacy(CompoundTagVariant const& component, TranslationResolver const& translate);
};

} // namespace companion
