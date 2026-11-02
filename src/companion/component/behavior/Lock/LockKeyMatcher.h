#pragma once

class ItemStackBase;

namespace companion {

struct ItemPredicate;

class LockKeyMatcher final {
public:
    [[nodiscard]] static bool matches(ItemPredicate const& predicate, ItemStackBase const& key) noexcept;
};

} // namespace companion
