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
    if (!normalized) {
        return nullptr;
    }

    if (auto const* all = getAll(stack)) {
        auto const it = all->mTags.find(*normalized);
        if (it != all->mTags.end()) {
            return &it->second;
        }
    }

    if (stack.mUserData) {
        auto const it = stack.mUserData->mTags.find(*normalized);
        if (it != stack.mUserData->mTags.end()) {
            return &it->second;
        }
        std::string const mcKey = "minecraft:" + std::string(*normalized);
        auto const        mcIt  = stack.mUserData->mTags.find(mcKey);
        if (mcIt != stack.mUserData->mTags.end()) {
            return &mcIt->second;
        }
    }

    return nullptr;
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
    if (!normalized || !stack.mUserData) {
        return;
    }

    std::string const key{*normalized};

    auto& tags = stack.mUserData->mTags;
    if (auto* components = findComponents(stack.mUserData.get())) {
        components->mTags.erase(key);
        if (components->empty()) {
            tags.erase(std::string{kComponentsKey});
        }
    }

    tags.erase(key);
    tags.erase("minecraft:" + key);

    if (tags.empty()) stack.mUserData.reset();
}

} // namespace companion
