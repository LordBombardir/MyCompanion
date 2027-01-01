#pragma once

class ItemStackBase;
class RecordItemComponent;

namespace companion {

class JukeboxTooltipContext final {
public:
    explicit JukeboxTooltipContext(ItemStackBase const* stack);
    ~JukeboxTooltipContext();

    JukeboxTooltipContext(JukeboxTooltipContext const&)            = delete;
    JukeboxTooltipContext& operator=(JukeboxTooltipContext const&) = delete;

    [[nodiscard]] static bool replacesNativeDescription(RecordItemComponent const& record);

private:
    ItemStackBase const*                             mStack;
    JukeboxTooltipContext const*                     mPrevious;
    static thread_local JukeboxTooltipContext const* mCurrent;
};

} // namespace companion
