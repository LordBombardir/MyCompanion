#include "companion/component/types/ItemModelComponent.h"

#include "companion/component/util/Identifier.h"
#include "companion/component/util/NbtUtils.h"
#include <mc/world/item/ItemStackBase.h>

namespace companion {

ll::Expected<CompoundTagVariant> ItemModelComponent::normalize(CompoundTagVariant const& raw) const {
    auto name = nbt::toString(raw, "item_model");
    if (!name) return ll::forwardError(name.error());
    if (!Identifier::isValid(*name)) return ll::makeStringError("item_model: expected a resource identifier");
    if (name->find(':') == std::string::npos) *name = "minecraft:" + *name;

    return CompoundTagVariant{StringTag{std::move(*name)}};
}

std::optional<std::string> ItemModelComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, kId);
    return value && value->is_string() ? std::optional<std::string>{value->get<StringTag>()} : std::nullopt;
}

std::string ItemModelComponent::effectiveId(ItemStackBase const& stack) {
    if (auto model = get(stack)) return *model;
    return stack.isNull() ? std::string{} : stack.getTypeName();
}

bool ItemModelComponent::matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const {
    return expected.is_string() && effectiveId(stack) == expected.get<StringTag>();
}

} // namespace companion
