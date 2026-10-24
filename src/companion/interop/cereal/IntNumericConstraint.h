#pragma once

#include <entt/core/type_info.hpp>

#include <mc/deps/cereal/BasicNumericConstraint.h>
#include <mc/deps/cereal/Constraint.h>
#include <mc/deps/cereal/ConstraintHandle.h>

namespace cereal {

// Client 26.51.1: ConstraintHandle::doValidate at 0x2ED4090 calls the numeric
// validator at 0x2ED4490. The SDK only provides empty template placeholders.
// Numeric validation also checks a positive multiple and exclusive endpoints.
template <>
class BasicNumericConstraint<int> {
public:
    int  mMinimum;
    int  mMaximum;
    int  mMultipleOf;
    bool mExclusiveMinimum;
    bool mExclusiveMaximum;
};

// Borrowed layout of the native handle. Inherit the SDK's actual Constraint
// fields and virtual interface; do not construct or own these game objects.
template <>
class ConstraintHandle<BasicNumericConstraint<int>> : public Constraint {
public:
    BasicNumericConstraint<int> mConstraint;
};

} // namespace cereal

namespace companion {

using IntNumericConstraintHandle = cereal::ConstraintHandle<cereal::BasicNumericConstraint<int>>;

// Type name confirmed by the executable's EnTT strings.
static_assert(entt::type_hash<cereal::BasicNumericConstraint<int>>::value() == 0x135196CC);

} // namespace companion
