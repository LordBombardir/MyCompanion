#pragma once

class CompoundTag;

namespace companion {

class LockNbtPredicate final {
public:
    // Compounds are subsets; list order is ignored and each expected element
    // must occur in the actual list. Empty lists require an empty actual list.
    [[nodiscard]] static bool matches(CompoundTag const& predicate, CompoundTag const& data);
};

} // namespace companion
