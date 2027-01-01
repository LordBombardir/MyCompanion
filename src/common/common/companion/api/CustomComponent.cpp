#include "companion/api/CustomComponent.h"

#include "companion/component/ComponentRegistry.h"
#include "companion/component/ComponentStorage.h"

#include <utility>

namespace companion::api {

class DescriptorItemComponent final : public ItemComponent {
public:
    explicit DescriptorItemComponent(CustomComponentDescriptor descriptor) : mDescriptor(std::move(descriptor)) {}

    [[nodiscard]] std::string_view getId() const override { return mDescriptor.id; }

    [[nodiscard]] ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override {
        if (mDescriptor.normalize) {
            return mDescriptor.normalize(raw);
        }

        return raw;
    }

    void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override {
        if (mDescriptor.apply) {
            mDescriptor.apply(stack, value);
            return;
        }

        ComponentStorage::set(stack, getId(), value);
    }

    void remove(ItemStackBase& stack) const override {
        if (mDescriptor.remove) {
            mDescriptor.remove(stack);
            return;
        }

        ComponentStorage::remove(stack, getId());
    }

    [[nodiscard]] std::optional<CompoundTagVariant> readValue(ItemStackBase const& stack) const override {
        if (mDescriptor.readValue) {
            return mDescriptor.readValue(stack);
        }

        return ItemComponent::readValue(stack);
    }

    [[nodiscard]] bool matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const override {
        if (mDescriptor.matchesValue) {
            return mDescriptor.matchesValue(stack, expected);
        }

        auto actual = readValue(stack);
        if (!actual) {
            return false;
        }

        auto normalizedActual = normalize(*actual);
        if (!normalizedActual) {
            return false;
        }

        CompoundTag left;
        CompoundTag right;
        left["value"]  = std::move(*normalizedActual);
        right["value"] = expected;

        return left.equals(right);
    }

private:
    CustomComponentDescriptor mDescriptor;
};

ComponentRegistration::ComponentRegistration(ComponentRegistration&& other) noexcept
: mToken(std::exchange(other.mToken, 0)) {}

ComponentRegistration& ComponentRegistration::operator=(ComponentRegistration&& other) noexcept {
    if (this != &other) {
        reset();
        mToken = std::exchange(other.mToken, 0);
    }

    return *this;
}

ComponentRegistration::~ComponentRegistration() { reset(); }

bool ComponentRegistration::valid() const noexcept { return mToken != 0; }

std::uint64_t ComponentRegistration::token() const noexcept { return mToken; }

void ComponentRegistration::reset() noexcept {
    if (mToken != 0) {
        ComponentRegistry::getInstance().unregisterCustom(mToken);
        mToken = 0;
    }
}

std::uint64_t ComponentRegistration::release() noexcept { return std::exchange(mToken, 0); }

ll::Expected<ComponentRegistration> registerCustomComponent(CustomComponentDescriptor descriptor) {
    auto token = registerCustomComponentRaw(std::move(descriptor));
    if (!token) {
        return ll::forwardError(token.error());
    }

    return ComponentRegistration{*token};
}

ll::Expected<ComponentRegistration> registerComponent(std::unique_ptr<ItemComponent> component) {
    auto token = ComponentRegistry::getInstance().registerCustom(std::move(component));
    if (!token) {
        return ll::forwardError(token.error());
    }

    return ComponentRegistration{*token};
}

ll::Expected<std::uint64_t> registerCustomComponentRaw(CustomComponentDescriptor descriptor) {
    auto component = std::make_unique<DescriptorItemComponent>(std::move(descriptor));
    return ComponentRegistry::getInstance().registerCustom(std::move(component));
}

bool unregisterCustomComponent(std::uint64_t token) { return ComponentRegistry::getInstance().unregisterCustom(token); }

} // namespace companion::api
