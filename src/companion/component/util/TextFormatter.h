#pragma once

#include <ll/api/Expected.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

#include <string>
#include <string_view>

namespace companion {

// Java text components -> Bedrock "§"-formatted strings.
class TextFormatter final {
public:
    TextFormatter() = delete;

    // Validates a Java text component: a string, a compound ({text|translate|keybind, color, bold, ..., extra})
    // or a list of text components.
    [[nodiscard]] static ll::Expected<> validate(CompoundTagVariant const& component, std::string_view what);

    // Flattens a Java text component into a Bedrock string with "§" formatting codes.
    // Named colors map to §0-§f; hex colors map to the nearest color of the Bedrock palette.
    // bold/italic/obfuscated -> §l/§o/§k; underlined/strikethrough are dropped.
    [[nodiscard]] static std::string toLegacy(CompoundTagVariant const& component);
};

} // namespace companion
