#pragma once

#include <mc/world/attribute/AttributeBuffType.h>

#include <optional>

class AttributeInstance;
struct AttributeModificationContext;

namespace companion {

[[nodiscard]] std::optional<float>
addInstantBuff(AttributeInstance& instance, AttributeModificationContext context, float amount, AttributeBuffType type);

} // namespace companion
