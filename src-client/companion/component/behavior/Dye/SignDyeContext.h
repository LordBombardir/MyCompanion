#pragma once

#include <mc/world/item/ItemColor.h>

#include <optional>

class Item;
class ItemStackBase;

namespace companion {

// The sign's text-color query only receives Item&. Retain the exact interaction
// stack's dye snapshot during that synchronous query.
class SignDyeContext final {
public:
    explicit SignDyeContext(ItemStackBase const& stack);
    ~SignDyeContext();

    SignDyeContext(SignDyeContext const&)            = delete;
    SignDyeContext& operator=(SignDyeContext const&) = delete;

    [[nodiscard]] static std::optional<ItemColor> color(Item const* item);

private:
    Item const*              mItem = nullptr;
    std::optional<ItemColor> mColor;
    SignDyeContext const*    mPrevious;

    static thread_local SignDyeContext const* mCurrent;
};

} // namespace companion
