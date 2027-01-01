#pragma once

#include "companion/api/Export.h"
#include "companion/component/ItemComponent.h"

#include <ll/api/Expected.h>

#include <mc/deps/nbt/CompoundTagVariant.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>

class ItemStackBase;

namespace companion::api {

struct CustomComponentDescriptor {
    std::string id;

    std::function<ll::Expected<CompoundTagVariant>(CompoundTagVariant const&)> normalize;
    std::function<void(ItemStackBase&, CompoundTagVariant const&)>             apply;
    std::function<void(ItemStackBase&)>                                        remove;
    std::function<std::optional<CompoundTagVariant>(ItemStackBase const&)>     readValue;
    std::function<bool(ItemStackBase const&, CompoundTagVariant const&)>       matchesValue;
};

class ComponentRegistration final {
public:
    ComponentRegistration() = default;

    explicit ComponentRegistration(std::uint64_t token) noexcept : mToken(token) {}

    ComponentRegistration(ComponentRegistration const&)            = delete;
    ComponentRegistration& operator=(ComponentRegistration const&) = delete;

    MYCOMPANION_API                        ComponentRegistration(ComponentRegistration&& other) noexcept;
    MYCOMPANION_API ComponentRegistration& operator=(ComponentRegistration&& other) noexcept;

    MYCOMPANION_API ~ComponentRegistration();

    MYCOMPANION_NDAPI bool valid() const noexcept;

    MYCOMPANION_NDAPI std::uint64_t token() const noexcept;

    MYCOMPANION_API void reset() noexcept;

    MYCOMPANION_API std::uint64_t release() noexcept;

private:
    std::uint64_t mToken = 0;
};

MYCOMPANION_NDAPI ll::Expected<ComponentRegistration> registerCustomComponent(CustomComponentDescriptor descriptor);

MYCOMPANION_NDAPI ll::Expected<ComponentRegistration> registerComponent(std::unique_ptr<ItemComponent> component);

MYCOMPANION_NDAPI ll::Expected<std::uint64_t> registerCustomComponentRaw(CustomComponentDescriptor descriptor);

MYCOMPANION_API bool unregisterCustomComponent(std::uint64_t token);

} // namespace companion::api
