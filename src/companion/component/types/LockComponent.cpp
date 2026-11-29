#include "companion/component/types/LockComponent.h"

#include "companion/component/behavior/Container/ContainerItemData.h"

namespace companion {
ll::Expected<CompoundTagVariant> LockComponent::normalize(CompoundTagVariant const& raw) const {
    auto predicate = ItemPredicate::parse(raw);
    if (!predicate) return ll::forwardError(predicate.error());

    return CompoundTagVariant{predicate->toNbt()};
}

void LockComponent::apply(ItemStackBase& stack, CompoundTagVariant const& value) const {
    ItemComponent::apply(stack, value);
    ContainerItemData::set(stack, kBlockTag, value);
}

void LockComponent::remove(ItemStackBase& stack) const {
    ItemComponent::remove(stack);
    ContainerItemData::erase(stack, kBlockTag);
}

std::optional<ItemPredicate> LockComponent::get(ItemStackBase const& stack) {
    auto const* value = ContainerItemData::get(stack, kBlockTag);
    if (!value) value = read(stack, kId);
    if (!value) return std::nullopt;

    auto predicate = ItemPredicate::parse(*value, false);
    return predicate ? std::optional<ItemPredicate>{std::move(*predicate)} : std::nullopt;
}

std::optional<CompoundTagVariant> LockComponent::readValue(ItemStackBase const& stack) const {
    if (auto const* tag = ContainerItemData::get(stack, kBlockTag)) return *tag;
    return ItemComponent::readValue(stack);
}

bool LockComponent::matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const {
    auto const* raw = ContainerItemData::get(stack, kBlockTag);
    if (!raw) raw = read(stack, kId);
    if (!raw || !expected.is_object()) return false;

    auto actual = normalize(*raw);
    return actual && actual->get<CompoundTag>().equals(expected.get<CompoundTag>());
}

} // namespace companion
