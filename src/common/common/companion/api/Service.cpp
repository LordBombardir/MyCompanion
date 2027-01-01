#include "companion/api/Service.h"

#include "companion/api/ItemComponents.h"
#include "companion/api/Utilities.h"
#include "companion/component/ComponentRegistry.h"
#include "companion/core/ApiServiceLifecycle.h"

#include <ll/api/mod/NativeMod.h>
#include <ll/api/service/ServiceManager.h>

#include <atomic>
#include <utility>

namespace companion::api {

static constexpr std::string_view ServiceInvalidatedMessage = "MyCompanion API service has been invalidated";

class CompanionServiceImpl final : public CompanionService {
public:
    void invalidate() override { mValid.store(false, std::memory_order_release); }

    [[nodiscard]] std::uint32_t getApiVersion() const noexcept override { return ApiVersion; }

    [[nodiscard]] bool isRegistered(std::string_view id) const override {
        if (!isValid()) {
            return false;
        }

        return companion::api::isRegistered(id);
    }

    [[nodiscard]] std::vector<std::string> listRegisteredIds() const override {
        if (!isValid()) {
            return {};
        }

        return companion::api::listRegisteredIds();
    }

    [[nodiscard]] std::optional<std::string> normalizeComponentId(std::string_view id) const override {
        if (!isValid()) {
            return std::nullopt;
        }

        return companion::api::normalizeComponentId(id);
    }

    [[nodiscard]] ll::Expected<std::uint64_t> registerCustomComponent(CustomComponentDescriptor descriptor) override {
        if (!isValid()) {
            return ll::makeStringError(std::string{ServiceInvalidatedMessage});
        }

        return companion::api::registerCustomComponentRaw(std::move(descriptor));
    }

    [[nodiscard]] ll::Expected<std::uint64_t> registerComponent(std::unique_ptr<ItemComponent> component) override {
        if (!isValid()) {
            return ll::makeStringError(std::string{ServiceInvalidatedMessage});
        }

        return ComponentRegistry::getInstance().registerCustom(std::move(component));
    }

    bool unregisterCustomComponent(std::uint64_t token) override {
        if (!isValid()) {
            return false;
        }

        return companion::api::unregisterCustomComponent(token);
    }

    [[nodiscard]] bool hasComponent(ItemStackBase const& stack, std::string_view id) const override {
        if (!isValid()) {
            return false;
        }

        return companion::api::hasComponent(stack, id);
    }

    [[nodiscard]] std::optional<CompoundTagVariant>
    getComponentNbt(ItemStackBase const& stack, std::string_view id) const override {
        if (!isValid()) {
            return std::nullopt;
        }

        return companion::api::getComponentNbt(stack, id);
    }

    [[nodiscard]] CompoundTag getAllComponentsNbt(ItemStackBase const& stack) const override {
        if (!isValid()) {
            return {};
        }

        return companion::api::getAllComponentsNbt(stack);
    }

    [[nodiscard]] std::optional<std::string>
    getComponentSnbt(ItemStackBase const& stack, std::string_view id) const override {
        if (!isValid()) {
            return std::nullopt;
        }

        return companion::api::getComponentSnbt(stack, id);
    }

    [[nodiscard]] std::string getAllComponentsSnbt(ItemStackBase const& stack) const override {
        if (!isValid()) {
            return {};
        }

        return companion::api::getAllComponentsSnbt(stack);
    }

    [[nodiscard]] ll::Expected<bool> matchesComponent(
        ItemStackBase const&      stack,
        std::string_view          id,
        CompoundTagVariant const& expected
    ) const override {
        if (!isValid()) {
            return ll::makeStringError(std::string{ServiceInvalidatedMessage});
        }

        return companion::api::matchesComponent(stack, id, expected);
    }

    [[nodiscard]] bool matchesPredicate(ItemStackBase const& stack, ItemPredicate const& predicate) const override {
        if (!isValid()) {
            return false;
        }

        return companion::api::matchesPredicate(stack, predicate);
    }

    [[nodiscard]] ll::Expected<void>
    setComponentNbt(ItemStackBase& stack, std::string_view id, CompoundTagVariant const& raw) override {
        if (!isValid()) {
            return ll::makeStringError(std::string{ServiceInvalidatedMessage});
        }

        return companion::api::setComponentNbt(stack, id, raw);
    }

    [[nodiscard]] ll::Expected<void>
    setComponentSnbt(ItemStackBase& stack, std::string_view id, std::string_view snbtValue) override {
        if (!isValid()) {
            return ll::makeStringError(std::string{ServiceInvalidatedMessage});
        }

        return companion::api::setComponentSnbt(stack, id, snbtValue);
    }

    [[nodiscard]] ll::Expected<void>
    setComponentJson(ItemStackBase& stack, std::string_view id, Json::Value const& jsonValue) override {
        if (!isValid()) {
            return ll::makeStringError(std::string{ServiceInvalidatedMessage});
        }

        return companion::api::setComponentJson(stack, id, jsonValue);
    }

    [[nodiscard]] ll::Expected<bool> removeComponent(ItemStackBase& stack, std::string_view id) override {
        if (!isValid()) {
            return ll::makeStringError(std::string{ServiceInvalidatedMessage});
        }

        return companion::api::removeComponent(stack, id);
    }

    std::size_t clearAllComponents(ItemStackBase& stack) override {
        if (!isValid()) {
            return 0;
        }

        return companion::api::clearAllComponents(stack);
    }

    [[nodiscard]] ll::Expected<void> applyPatchNbt(ItemStackBase& stack, CompoundTag const& patch) override {
        if (!isValid()) {
            return ll::makeStringError(std::string{ServiceInvalidatedMessage});
        }

        return companion::api::applyPatchNbt(stack, patch);
    }

    [[nodiscard]] ll::Expected<void> applyPatchSnbt(ItemStackBase& stack, std::string_view snbt) override {
        if (!isValid()) {
            return ll::makeStringError(std::string{ServiceInvalidatedMessage});
        }

        return companion::api::applyPatchSnbt(stack, snbt);
    }

    [[nodiscard]] ll::Expected<void> applyPatchJson(ItemStackBase& stack, Json::Value const& patch) override {
        if (!isValid()) {
            return ll::makeStringError(std::string{ServiceInvalidatedMessage});
        }

        return companion::api::applyPatchJson(stack, patch);
    }

    [[nodiscard]] ll::Expected<ItemStack>
    createItemStack(std::string_view itemId, int count, int aux, std::string_view patchSnbt) override {
        if (!isValid()) {
            return ll::makeStringError(std::string{ServiceInvalidatedMessage});
        }

        return companion::api::createItemStack(itemId, count, aux, patchSnbt);
    }

    [[nodiscard]] ll::Expected<ItemStack>
    giveItem(Player& player, std::string_view itemId, int count, int aux, std::string_view patchSnbt) override {
        if (!isValid()) {
            return ll::makeStringError(std::string{ServiceInvalidatedMessage});
        }

        return companion::api::giveItem(player, itemId, count, aux, patchSnbt);
    }

    [[nodiscard]] std::string formatTextComponent(CompoundTagVariant const& text, bool italicDefault) const override {
        if (!isValid()) {
            return {};
        }

        return companion::api::formatTextComponent(text, italicDefault);
    }

    [[nodiscard]] ll::Expected<std::string>
    formatTextComponentSnbt(std::string_view snbtOrJson, bool italicDefault) const override {
        if (!isValid()) {
            return ll::makeStringError(std::string{ServiceInvalidatedMessage});
        }

        return companion::api::formatTextComponentSnbt(snbtOrJson, italicDefault);
    }

    [[nodiscard]] bool isValidIdentifier(std::string_view id) const override {
        if (!isValid()) {
            return false;
        }

        return companion::api::isValidIdentifier(id);
    }

    [[nodiscard]] CompoundTagVariant jsonToNbt(Json::Value const& value) const override {
        if (!isValid()) {
            return {};
        }

        return companion::api::jsonToNbt(value);
    }

    [[nodiscard]] Json::Value nbtToJson(CompoundTagVariant const& value) const override {
        if (!isValid()) {
            return Json::Value{};
        }

        return companion::api::nbtToJson(value);
    }

    [[nodiscard]] ll::Expected<CompoundTag> parseCommandComponentSyntax(std::string_view bracketList) const override {
        if (!isValid()) {
            return ll::makeStringError(std::string{ServiceInvalidatedMessage});
        }

        return companion::api::parseCommandComponentSyntax(bracketList);
    }

private:
    [[nodiscard]] bool isValid() const noexcept { return mValid.load(std::memory_order_acquire); }

    std::atomic_bool mValid{true};
};

ll::Expected<void> registerApiService(ll::mod::NativeMod& mod) {
    auto owner = ll::mod::NativeMod::getByHandle(mod.getHandle());
    if (!owner) {
        owner = ll::mod::NativeMod::current();
    }

    auto service = std::make_shared<CompanionServiceImpl>();
    if (!ll::service::ServiceManager::getInstance().registerService(service, owner)) {
        return ll::makeStringError("Could not register CompanionService with ServiceManager");
    }

    return {};
}

void unregisterApiService() {
    ll::service::ServiceManager::getInstance().unregisterService(CompanionService::ServiceId);
}

} // namespace companion::api
