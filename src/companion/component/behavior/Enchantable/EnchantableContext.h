#pragma once

#include <optional>

class Item;
class ItemStackBase;

namespace companion {

// The native picker receives only Item*. Keep the stack's value within the
// synchronous call that supplied it, including barriers for ordinary stacks.
class EnchantableContext final {
public:
    explicit EnchantableContext(ItemStackBase const& stack);
    ~EnchantableContext();

    EnchantableContext(EnchantableContext const&)            = delete;
    EnchantableContext& operator=(EnchantableContext const&) = delete;

    [[nodiscard]] static std::optional<int> value(Item const* item);

private:
    Item const*               mItem = nullptr;
    std::optional<int>        mValue;
    EnchantableContext const* mPrevious;

    static thread_local EnchantableContext const* mCurrent;
};

// Called by the three native read sites. Other callers retain the virtual getter.
[[nodiscard]] int readStackEnchantability(Item const* item);

} // namespace companion
