#pragma once

#include "companion/component/behavior/TooltipDisplay/TooltipSection.h"

class ItemStackBase;

namespace companion {

// A nested tooltip (for example, a container's contents) must use its own policy.
class TooltipDisplayContext final {
public:
    explicit TooltipDisplayContext(ItemStackBase const& stack);
    TooltipDisplayContext(ItemStackBase const& stack, TooltipSectionPolicy policy, bool prepared);

    ~TooltipDisplayContext();

    TooltipDisplayContext(TooltipDisplayContext const&)            = delete;
    TooltipDisplayContext& operator=(TooltipDisplayContext const&) = delete;

    [[nodiscard]] TooltipSectionPolicy const& policy() const { return mPolicy; }

    [[nodiscard]] static bool hides(TooltipSection section);
    [[nodiscard]] static bool hides(ItemStackBase const& stack, TooltipSection section);
    [[nodiscard]] static bool hidesEnchantments(ItemStackBase const& stack);
    [[nodiscard]] static bool isPrepared(ItemStackBase const& stack);

private:
    ItemStackBase const*         mStack;
    TooltipSectionPolicy         mPolicy;
    bool                         mPrepared;
    TooltipDisplayContext const* mPrevious;
};

} // namespace companion
