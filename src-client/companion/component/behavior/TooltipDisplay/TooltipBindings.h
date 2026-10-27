#pragma once

#include <string>

class ContainerScreenController;
class UIPropertyBag;

namespace companion {

class TooltipBindings final {
public:
    static bool apply(
        ContainerScreenController const& controller,
        std::string const&               bindingName,
        std::string const&               bindingNameOverride,
        UIPropertyBag&                   bag
    );
};

} // namespace companion
