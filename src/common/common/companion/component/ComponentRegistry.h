#pragma once

#include "companion/api/Export.h"
#include "companion/component/ItemComponent.h"

#include <ll/api/base/Containers.h>

#include <concepts>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace companion {

class ComponentRegistry final {
public:
    MYCOMPANION_NDAPI static ComponentRegistry& getInstance();

    template <std::derived_from<ItemComponent> T, class... Args>
    T& add(Args&&... args) {
        auto component = std::make_unique<T>(std::forward<Args>(args)...);
        return static_cast<T&>(addComponentInternal(std::move(component)));
    }

    MYCOMPANION_API void registerBuiltins();

    MYCOMPANION_NDAPI ll::Expected<std::uint64_t> registerCustom(std::unique_ptr<ItemComponent> component);

    MYCOMPANION_API bool unregisterCustom(std::uint64_t token);

    // Accepts "minecraft:rarity", "mycompanion:rarity", "rarity", or custom "<ns>:<path>".
    // Returns nullptr for unknown ids.
    MYCOMPANION_NDAPI ItemComponent const* find(std::string_view id) const;

    [[nodiscard]] bool contains(std::string_view id) const { return find(id) != nullptr; }

    MYCOMPANION_NDAPI std::vector<std::string> listIds() const;

    MYCOMPANION_NDAPI bool isBuiltin(std::string_view id) const;

    MYCOMPANION_NDAPI CompoundTag readStack(ItemStackBase const& stack) const;

    // Strips "minecraft:" and "mycompanion:"; preserves valid custom "<ns>:<path>" ids.
    MYCOMPANION_NDAPI static std::optional<std::string_view> normalizeId(std::string_view id);

private:
    MYCOMPANION_API ItemComponent& addComponentInternal(std::unique_ptr<ItemComponent> component);

    template <std::derived_from<ItemComponent> T, class... Args>
    T& addBuiltin(Args&&... args) {
        auto& ref = add<T>(std::forward<Args>(args)...);
        mBuiltinIds.insert(std::string{ref.getId()});
        return ref;
    }

    ll::OrderedMap<std::string, std::unique_ptr<ItemComponent>, std::less<>> mComponents;
    ll::DenseSet<std::string>                                                mBuiltinIds;
    ll::DenseMap<std::uint64_t, std::string>                                 mCustomTokens;
    std::uint64_t                                                            mNextCustomToken    = 1;
    bool                                                                     mBuiltinsRegistered = false;
};

} // namespace companion
