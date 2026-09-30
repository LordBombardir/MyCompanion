#include "companion/component/ComponentStorage.h"

#include "companion/component/ComponentRegistry.h"

#include <mc/world/item/ItemStackBase.h>

#include <memory>
#include <string>

namespace companion {

namespace {

CompoundTag* findComponents(CompoundTag* userData) {
    if (!userData) {
        return nullptr;
    }

    auto const it = userData->mTags.find(ComponentStorage::kComponentsKey);
    if (it == userData->mTags.end() || !it->second.is_object()) {
        return nullptr;
    }

    return &it->second.get<CompoundTag>();
}

} // namespace

CompoundTag const* ComponentStorage::getAll(ItemStackBase const& stack) {
    return findComponents(stack.mUserData.get());
}

CompoundTagVariant const* ComponentStorage::get(ItemStackBase const& stack, std::string_view id) {
    auto const normalized = ComponentRegistry::normalizeId(id);

    auto const* all = getAll(stack);
    if (!normalized || !all) {
        return nullptr;
    }

    auto const it = all->mTags.find(*normalized);
    return it == all->mTags.end() ? nullptr : &it->second;
}

void ComponentStorage::set(ItemStackBase& stack, std::string_view id, CompoundTagVariant value) {
    auto const normalized = ComponentRegistry::normalizeId(id);
    if (!normalized) {
        return;
    }

    if (!stack.mUserData) {
        stack.mUserData = std::make_unique<CompoundTag>();
    }

    auto* components = findComponents(stack.mUserData.get());
    if (!components) {
        (*stack.mUserData)[kComponentsKey] = CompoundTagVariant::object();
        components                         = findComponents(stack.mUserData.get());
    }

    (*components)[*normalized] = std::move(value);
}

void ComponentStorage::remove(ItemStackBase& stack, std::string_view id) {
    auto const normalized = ComponentRegistry::normalizeId(id);

    auto* components = findComponents(stack.mUserData.get());
    if (!normalized || !components) {
        return;
    }

    components->mTags.erase(std::string{*normalized});
    if (components->mTags.empty()) {
        stack.mUserData->mTags.erase(std::string{kComponentsKey});
        if (stack.mUserData->mTags.empty()) {
            stack.mUserData.reset();
        }
    }
}

} // namespace companion
