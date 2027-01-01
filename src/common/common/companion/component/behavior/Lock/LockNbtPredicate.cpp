#include "companion/component/behavior/Lock/LockNbtPredicate.h"

#include "companion/component/util/NbtUtils.h"

namespace companion {

static constexpr unsigned MaxDepth       = 64;
static constexpr unsigned MaxComparisons = 65536;

template <class Expected, class Actual>
static bool matchesValue(Expected const& expected, Actual const& actual, unsigned depth, unsigned& remaining);

static bool
matchesCompound(CompoundTag const& expected, CompoundTag const& actual, unsigned depth, unsigned& remaining) {
    if (depth > MaxDepth || remaining == 0) return false;
    --remaining;

    for (auto const& [key, value] : expected.mTags) {
        auto const* present = nbt::find(actual, key);
        if (!present || !matchesValue(value, *present, depth + 1, remaining)) return false;
    }

    return true;
}

template <class Expected, class Actual>
static bool matchesValue(Expected const& expected, Actual const& actual, unsigned depth, unsigned& remaining) {
    if (depth > MaxDepth || remaining == 0 || expected.getId() != actual.getId()) return false;

    --remaining;

    if (expected.getId() == Tag::Compound) {
        return matchesCompound(
            expected.template get<CompoundTag>(),
            actual.template get<CompoundTag>(),
            depth,
            remaining
        );
    }

    if (expected.getId() == Tag::List) {
        auto const& wanted  = expected.template get<ListTag>();
        auto const& present = actual.template get<ListTag>();

        if (wanted.empty()) return present.empty();

        for (auto const& element : wanted) {
            bool found = false;
            for (auto const& candidate : present) {
                if (matchesValue(element, candidate, depth + 1, remaining)) {
                    found = true;
                    break;
                }

                if (remaining == 0) return false;
            }

            if (!found) return false;
        }

        return true;
    }

    // Native NBT equality preserves numeric tag types and array contents.
    // Wrapping scalar leaves also works for SDK UniqueTagPtr list elements.
    CompoundTag left, right;
    left["value"]  = CompoundTagVariant{expected};
    right["value"] = CompoundTagVariant{actual};

    return left.equals(right);
}

bool LockNbtPredicate::matches(CompoundTag const& predicate, CompoundTag const& data) {
    unsigned remaining = MaxComparisons;
    return matchesCompound(predicate, data, 0, remaining);
}

} // namespace companion
