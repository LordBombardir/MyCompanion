#pragma once

#include "companion/api/CustomComponent.h"
#include "companion/api/Export.h"

#include <ll/api/Expected.h>
#include <ll/api/service/Service.h>

#include <mc/deps/json/Value.h>
#include <mc/deps/nbt/CompoundTag.h>
#include <mc/deps/nbt/CompoundTagVariant.h>
#include <mc/world/item/ItemStack.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

class ItemStackBase;
class Player;

namespace companion {
struct ItemPredicate;
}

namespace companion::api {

struct CompanionServiceTag {};

// Pure virtual interface for optional consumers that do not link against MyCompanion.lib.
class CompanionService : public ll::service::ServiceImpl<CompanionServiceTag, ApiVersion> {
public:
    ~CompanionService() override = default;

    [[nodiscard]] virtual std::uint32_t getApiVersion() const noexcept = 0;

    // Registry & inspection.
    [[nodiscard]] virtual bool                       isRegistered(std::string_view id) const         = 0;
    [[nodiscard]] virtual std::vector<std::string>   listRegisteredIds() const                       = 0;
    [[nodiscard]] virtual std::optional<std::string> normalizeComponentId(std::string_view id) const = 0;

    // Custom component registration.
    [[nodiscard]] virtual ll::Expected<std::uint64_t> registerCustomComponent(CustomComponentDescriptor descriptor) = 0;
    [[nodiscard]] virtual ll::Expected<std::uint64_t> registerComponent(std::unique_ptr<ItemComponent> component)   = 0;
    virtual bool                                      unregisterCustomComponent(std::uint64_t token)                = 0;

    // Stack inspection.
    [[nodiscard]] virtual bool hasComponent(ItemStackBase const& stack, std::string_view id) const = 0;
    [[nodiscard]] virtual std::optional<CompoundTagVariant>
                                      getComponentNbt(ItemStackBase const& stack, std::string_view id) const = 0;
    [[nodiscard]] virtual CompoundTag getAllComponentsNbt(ItemStackBase const& stack) const                  = 0;
    [[nodiscard]] virtual std::optional<std::string>
                                      getComponentSnbt(ItemStackBase const& stack, std::string_view id) const = 0;
    [[nodiscard]] virtual std::string getAllComponentsSnbt(ItemStackBase const& stack) const                  = 0;
    [[nodiscard]] virtual ll::Expected<bool>
    matchesComponent(ItemStackBase const& stack, std::string_view id, CompoundTagVariant const& expected) const   = 0;
    [[nodiscard]] virtual bool matchesPredicate(ItemStackBase const& stack, ItemPredicate const& predicate) const = 0;

    // Universal validated mutations.
    [[nodiscard]] virtual ll::Expected<void>
    setComponentNbt(ItemStackBase& stack, std::string_view id, CompoundTagVariant const& raw) = 0;
    [[nodiscard]] virtual ll::Expected<void>
    setComponentSnbt(ItemStackBase& stack, std::string_view id, std::string_view snbtValue) = 0;
    [[nodiscard]] virtual ll::Expected<void>
    setComponentJson(ItemStackBase& stack, std::string_view id, Json::Value const& jsonValue)           = 0;
    [[nodiscard]] virtual ll::Expected<bool> removeComponent(ItemStackBase& stack, std::string_view id) = 0;
    virtual std::size_t                      clearAllComponents(ItemStackBase& stack)                   = 0;

    // Atomic batch patches & item creation/giving.
    [[nodiscard]] virtual ll::Expected<void> applyPatchNbt(ItemStackBase& stack, CompoundTag const& patch)  = 0;
    [[nodiscard]] virtual ll::Expected<void> applyPatchSnbt(ItemStackBase& stack, std::string_view snbt)    = 0;
    [[nodiscard]] virtual ll::Expected<void> applyPatchJson(ItemStackBase& stack, Json::Value const& patch) = 0;
    [[nodiscard]] virtual ll::Expected<ItemStack>
    createItemStack(std::string_view itemId, int count = 1, int aux = 0, std::string_view patchSnbt = {}) = 0;
    [[nodiscard]] virtual ll::Expected<ItemStack>
    giveItem(Player& player, std::string_view itemId, int count = 1, int aux = 0, std::string_view patchSnbt = {}) = 0;

    // Utilities.
    [[nodiscard]] virtual std::string
    formatTextComponent(CompoundTagVariant const& text, bool italicDefault = true) const = 0;
    [[nodiscard]] virtual ll::Expected<std::string>
    formatTextComponentSnbt(std::string_view snbtOrJson, bool italicDefault = true) const                           = 0;
    [[nodiscard]] virtual bool                      isValidIdentifier(std::string_view id) const                    = 0;
    [[nodiscard]] virtual CompoundTagVariant        jsonToNbt(Json::Value const& value) const                       = 0;
    [[nodiscard]] virtual Json::Value               nbtToJson(CompoundTagVariant const& value) const                = 0;
    [[nodiscard]] virtual ll::Expected<CompoundTag> parseCommandComponentSyntax(std::string_view bracketList) const = 0;
};

} // namespace companion::api
