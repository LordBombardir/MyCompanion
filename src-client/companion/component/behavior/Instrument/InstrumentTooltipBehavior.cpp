#include "companion/component/behavior/Instrument/InstrumentTooltipBehavior.h"

#include "companion/component/behavior/TooltipDisplay/TooltipDisplayContext.h"
#include "companion/component/types/InstrumentComponent.h"
#include "companion/component/util/TextFormatter.h"

#include <mc/locale/I18n.h>
#include <mc/safety/RedactableString.h>

namespace companion {

bool InstrumentTooltipBehavior::replacesNativeDescription(ItemStackBase const& stack) {
    return InstrumentComponent::get(stack).has_value();
}

void InstrumentTooltipBehavior::append(ItemStackBase const& stack, Bedrock::Safety::RedactableString& text) {
    if (TooltipDisplayContext::hides(stack, TooltipSection::Instrument)) return;

    auto const instrument = InstrumentComponent::get(stack);
    if (!instrument) return;

    auto styled     = CompoundTagVariant::object();
    styled["color"] = "gray";

    auto content = CompoundTagVariant::array();
    content.push_back(instrument->mDescription);

    styled["extra"] = std::move(content);

    auto const description = TextFormatter::toLegacy(
        styled,
        [](std::string const& key, std::vector<std::string> const& params, std::optional<std::string> const& fallback) {
            auto& locale = getI18n();
            if (fallback && locale.get(key, nullptr) == key) {
                return locale.get(*fallback, params, nullptr);
            }

            return locale.get(key, params, nullptr);
        }
    );

    if (!description.empty()) text += "\n" + description + "\xc2\xa7r";
}

} // namespace companion
