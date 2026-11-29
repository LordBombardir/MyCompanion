#include "companion/component/ItemComponent.h"

#include "companion/component/ComponentStorage.h"
#include "companion/component/util/NbtUtils.h"
#include "companion/component/util/TextFormatter.h"

namespace companion {

void ItemComponent::apply(ItemStackBase& stack, CompoundTagVariant const& value) const {
    ComponentStorage::set(stack, getId(), value);
}

void ItemComponent::remove(ItemStackBase& stack) const { ComponentStorage::remove(stack, getId()); }

std::optional<CompoundTagVariant> ItemComponent::readValue(ItemStackBase const& stack) const {
    if (auto const* value = read(stack, getId())) return *value;
    return std::nullopt;
}

bool ItemComponent::matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const {
    auto const* raw = read(stack, getId());
    if (!raw) return false;

    auto actual = normalize(*raw);
    if (!actual) return false;

    CompoundTag left, right;
    left["value"]  = std::move(*actual);
    right["value"] = expected;

    return left.equals(right);
}

CompoundTagVariant const* ItemComponent::read(ItemStackBase const& stack, std::string_view id) {
    return ComponentStorage::get(stack, id);
}

// ---- UnitComponent ----

ll::Expected<CompoundTagVariant> UnitComponent::normalize(CompoundTagVariant const& raw) const {
    if (!raw.is_object() || !raw.get<CompoundTag>().empty()) {
        return ll::makeStringError("expected an empty compound {}");
    }

    return CompoundTagVariant::object();
}

bool UnitComponent::isPresent(ItemStackBase const& stack, std::string_view id) { return read(stack, id) != nullptr; }

// ---- IntRangeComponent ----

ll::Expected<CompoundTagVariant> IntRangeComponent::normalize(CompoundTagVariant const& raw) const {
    auto result = nbt::toInt(raw, "value", mMin, mMax);
    if (!result) {
        return ll::forwardError(result.error());
    }

    return CompoundTagVariant{IntTag{*result}};
}

std::optional<int> IntRangeComponent::readInt(ItemStackBase const& stack, std::string_view id) {
    auto const* value = read(stack, id);
    if (!value) {
        return std::nullopt;
    }

    auto const integer = nbt::asInteger(*value);
    if (!integer) {
        return std::nullopt;
    }

    return static_cast<int>(*integer);
}

// ---- BoolComponent ----

ll::Expected<CompoundTagVariant> BoolComponent::normalize(CompoundTagVariant const& raw) const {
    auto result = nbt::toBool(raw, "value");
    if (!result) {
        return ll::forwardError(result.error());
    }

    return CompoundTagVariant{*result};
}

std::optional<bool> BoolComponent::readBool(ItemStackBase const& stack, std::string_view id) {
    auto const* value = read(stack, id);
    if (!value) {
        return std::nullopt;
    }

    auto result = nbt::toBool(*value, id);
    if (!result) {
        return std::nullopt;
    }

    return *result;
}

// ---- TextValueComponent ----

ll::Expected<CompoundTagVariant> TextValueComponent::normalize(CompoundTagVariant const& raw) const {
    if (auto result = TextFormatter::validate(raw, "value"); !result) {
        return ll::forwardError(result.error());
    }

    return raw;
}

} // namespace companion
