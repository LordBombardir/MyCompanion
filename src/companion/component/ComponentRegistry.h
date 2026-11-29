#pragma once

#include "companion/component/ItemComponent.h"

#include <concepts>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace companion {

class ComponentRegistry final {
public:
    static ComponentRegistry& getInstance();

    template <std::derived_from<ItemComponent> T, class... Args>
    T& add(Args&&... args) {
        auto component = std::make_unique<T>(std::forward<Args>(args)...);

        auto& ref = *component;

        mComponents.insert_or_assign(std::string{ref.getId()}, std::move(component));
        return ref;
    }

    void registerBuiltins();

    // Accepts "minecraft:rarity" or "rarity". Returns nullptr for unknown ids.
    [[nodiscard]] ItemComponent const* find(std::string_view id) const;

    [[nodiscard]] bool contains(std::string_view id) const { return find(id) != nullptr; }

    [[nodiscard]] CompoundTag readStack(ItemStackBase const& stack) const;

    // Strips the "minecraft:" namespace; std::nullopt for other namespaces or empty ids.
    [[nodiscard]] static std::optional<std::string_view> normalizeId(std::string_view id);

private:
    std::map<std::string, std::unique_ptr<ItemComponent>, std::less<>> mComponents;
};

} // namespace companion
