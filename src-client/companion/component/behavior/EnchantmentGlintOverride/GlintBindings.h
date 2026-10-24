#pragma once

#include <string>

class ItemStackBase;
class LocalPlayer;
class UIPropertyBag;

namespace companion {

class GlintBindings final {
public:
    static void applyCollection(
        ItemStackBase const* stack,
        std::string const&   bindingName,
        unsigned int         bindingNameHash,
        std::string const&   bindingNameOverride,
        UIPropertyBag&       bag
    );
    static void applyCursor(
        ItemStackBase const* cursorStack,
        std::string const&   bindingName,
        unsigned int         bindingNameHash,
        std::string const&   bindingNameOverride,
        UIPropertyBag&       bag
    );
};

} // namespace companion
