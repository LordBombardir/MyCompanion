#include "companion/component/util/Identifier.h"

namespace companion {

static bool isNamespaceChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
}

static bool isPathChar(char c) { return isNamespaceChar(c) || c == '/'; }

bool Identifier::isValid(std::string_view id) {
    std::string_view path = id;

    if (auto const colon = id.find(':'); colon != std::string_view::npos) {
        std::string_view const ns = id.substr(0, colon);

        path = id.substr(colon + 1);
        if (ns.empty()) return false;

        for (char c : ns) {
            if (!isNamespaceChar(c)) return false;
        }
    }

    if (path.empty()) return false;
    for (char c : path) {
        if (!isPathChar(c)) return false;
    }

    return true;
}

} // namespace companion
