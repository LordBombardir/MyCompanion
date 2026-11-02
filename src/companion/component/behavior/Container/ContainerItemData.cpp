#include "companion/component/behavior/Container/ContainerItemData.h"

#include "companion/component/util/NbtUtils.h"

#include <mc/world/item/ItemStackBase.h>

namespace companion {

namespace {

CompoundTag* wrapped(ItemStackBase& stack) {
    if (!stack.mUserData) return nullptr;

    auto found = stack.mUserData->mTags.find("BlockEntityTag");
    return found != stack.mUserData->mTags.end() && found->second.is_object() ? &found->second.get<CompoundTag>()
                                                                              : nullptr;
}

} // namespace

void ContainerItemData::set(ItemStackBase& stack, std::string_view key, CompoundTagVariant value) {
    if (!stack.mUserData) stack.mUserData = std::make_unique<CompoundTag>();
    if (auto* tag = wrapped(stack)) (*tag)[key] = value;

    (*stack.mUserData)[key] = std::move(value);
}

void ContainerItemData::erase(ItemStackBase& stack, std::string_view key) {
    if (!stack.mUserData) return;
    if (auto* tag = wrapped(stack)) tag->mTags.erase(std::string(key));

    stack.mUserData->mTags.erase(std::string(key));
}

CompoundTagVariant const* ContainerItemData::get(ItemStackBase const& stack, std::string_view key) {
    if (!stack.mUserData) return nullptr;
    if (auto const* data = nbt::find(*stack.mUserData, "BlockEntityTag"); data && data->is_object()) {
        if (auto const* value = nbt::find(data->get<CompoundTag>(), key)) return value;
    }

    return nbt::find(*stack.mUserData, key);
}

} // namespace companion
