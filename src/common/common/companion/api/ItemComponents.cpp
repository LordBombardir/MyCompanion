#include "companion/api/ItemComponents.h"

#include "companion/api/Utilities.h"
#include "companion/component/ComponentPatch.h"
#include "companion/component/ComponentRegistry.h"
#include "companion/component/ComponentStorage.h"
#include "companion/component/behavior/Lock/LockKeyMatcher.h"
#include "companion/component/util/NbtUtils.h"
#include "companion/core/ComponentEventDispatch.h"
#include "companion/runtime/context/ActiveItemStackGuard.h"

#include <mc/deps/nbt/ByteTag.h>
#include <mc/deps/nbt/Tag.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStackBase.h>

#include <fmt/format.h>

#include <algorithm>

namespace companion::api {

static std::string canonicalBuilderKey(std::string_view id) {
    if (auto const normalized = ComponentRegistry::normalizeId(id)) {
        return std::string{*normalized};
    }

    return std::string{id};
}

static void setPatchValue(CompoundTag& patch, std::string_view id, CompoundTagVariant value) {
    std::string const key = canonicalBuilderKey(id);
    patch.mTags.erase("!" + key);
    patch[key] = std::move(value);
}

bool isRegistered(std::string_view id) { return ComponentRegistry::getInstance().contains(id); }

std::vector<std::string> listRegisteredIds() { return ComponentRegistry::getInstance().listIds(); }

std::optional<std::string> normalizeComponentId(std::string_view id) {
    auto const normalized = ComponentRegistry::normalizeId(id);
    if (!normalized) {
        return std::nullopt;
    }

    return std::string{*normalized};
}

bool hasComponent(ItemStackBase const& stack, std::string_view id) {
    auto const& registry = ComponentRegistry::getInstance();
    if (auto const* component = registry.find(id)) {
        return component->readValue(stack).has_value() || ComponentStorage::has(stack, component->getId());
    }

    return ComponentStorage::has(stack, id);
}

std::optional<CompoundTagVariant> getComponentNbt(ItemStackBase const& stack, std::string_view id) {
    auto const& registry = ComponentRegistry::getInstance();
    if (auto const* component = registry.find(id)) {
        if (auto value = component->readValue(stack)) {
            return value;
        }

        if (auto const* stored = ComponentStorage::get(stack, component->getId())) {
            return *stored;
        }

        return std::nullopt;
    }

    if (auto const* stored = ComponentStorage::get(stack, id)) {
        return *stored;
    }

    return std::nullopt;
}

CompoundTag getAllComponentsNbt(ItemStackBase const& stack) {
    return ComponentRegistry::getInstance().readStack(stack);
}

std::optional<std::string> getComponentSnbt(ItemStackBase const& stack, std::string_view id) {
    auto value = getComponentNbt(stack, id);
    if (!value) {
        return std::nullopt;
    }

    return value->toSnbt(SnbtFormat::Minimize);
}

std::string getAllComponentsSnbt(ItemStackBase const& stack) {
    return getAllComponentsNbt(stack).toSnbt(SnbtFormat::Minimize);
}

ll::Expected<bool>
matchesComponent(ItemStackBase const& stack, std::string_view id, CompoundTagVariant const& expected) {
    auto const* component = ComponentRegistry::getInstance().find(id);
    if (!component) {
        return ll::makeStringError(fmt::format("Unknown component: {}", id));
    }

    auto normalized = component->normalize(expected);
    if (!normalized) {
        return ll::makeStringError(
            fmt::format(
                "Invalid component {}: {}",
                formatComponentDisplayId(component->getId()),
                normalized.error().message()
            )
        );
    }

    return component->matchesValue(stack, *normalized);
}

bool matchesPredicate(ItemStackBase const& stack, ItemPredicate const& predicate) {
    return LockKeyMatcher::matches(predicate, stack);
}

ll::Expected<void> setComponentNbt(ItemStackBase& stack, std::string_view id, CompoundTagVariant const& raw) {
    auto const* component = ComponentRegistry::getInstance().find(id);
    if (!component) {
        return ll::makeStringError(fmt::format("Unknown component: {}", id));
    }

    auto normalized = component->normalize(raw);
    if (!normalized) {
        return ll::makeStringError(
            fmt::format(
                "Invalid component {}: {}",
                formatComponentDisplayId(component->getId()),
                normalized.error().message()
            )
        );
    }

    applyComponentWithEvents(stack, *component, *normalized);
    return {};
}

ll::Expected<void> setComponentSnbt(ItemStackBase& stack, std::string_view id, std::string_view snbtValue) {
    auto const trimmed = nbt::trimWhitespace(snbtValue);
    if (trimmed.empty()) {
        return ll::makeStringError("Component SNBT value must not be empty");
    }

    auto parsed = CompoundTagVariant::parse(trimmed);
    if (!parsed) {
        return ll::forwardError(parsed.error());
    }

    return setComponentNbt(stack, id, *parsed);
}

ll::Expected<void> setComponentJson(ItemStackBase& stack, std::string_view id, Json::Value const& jsonValue) {
    auto converted = nbt::fromJson(jsonValue);
    if (!converted) {
        return ll::forwardError(converted.error());
    }

    return setComponentNbt(stack, id, *converted);
}

ll::Expected<bool> removeComponent(ItemStackBase& stack, std::string_view id) {
    auto const* component = ComponentRegistry::getInstance().find(id);
    if (!component) {
        return ll::makeStringError(fmt::format("Unknown component: {}", id));
    }

    if (!hasComponent(stack, component->getId())) {
        return false;
    }

    return removeComponentWithEvents(stack, *component);
}

std::size_t clearAllComponents(ItemStackBase& stack) {
    auto const& registry = ComponentRegistry::getInstance();

    std::vector<std::string> presentIds;
    for (auto const& id : registry.listIds()) {
        auto const* component = registry.find(id);
        if (!component) {
            continue;
        }

        if (component->readValue(stack).has_value() || ComponentStorage::has(stack, component->getId())) {
            presentIds.emplace_back(component->getId());
        }
    }

    std::size_t removedCount = 0;
    for (auto const& id : presentIds) {
        auto const* component = registry.find(id);
        if (component && removeComponentWithEvents(stack, *component)) {
            ++removedCount;
        }
    }

    if (auto const* remaining = ComponentStorage::getAll(stack)) {
        std::vector<std::string> unknownKeys;
        unknownKeys.reserve(remaining->mTags.size());
        for (auto const& [key, value] : remaining->mTags) {
            if (!registry.contains(key)) {
                unknownKeys.push_back(key);
            }
        }

        for (auto const& key : unknownKeys) {
            bool const had = ComponentStorage::has(stack, key);
            ComponentStorage::remove(stack, key);
            if (had && !ComponentStorage::has(stack, key)) {
                ++removedCount;
            }
        }
    }

    return removedCount;
}

ll::Expected<void> applyPatchNbt(ItemStackBase& stack, CompoundTag const& patch) {
    auto parsed = ComponentPatch::parse(patch);
    if (!parsed) {
        return ll::forwardError(parsed.error());
    }

    parsed->applyTo(stack);
    return {};
}

ll::Expected<void> applyPatchSnbt(ItemStackBase& stack, std::string_view snbt) {
    auto const trimmed = nbt::trimWhitespace(snbt);
    if (trimmed.empty()) {
        return {};
    }

    if (trimmed.starts_with('[')) {
        auto parsed = parseCommandComponentSyntax(trimmed);
        if (!parsed) {
            return ll::forwardError(parsed.error());
        }

        return applyPatchNbt(stack, *parsed);
    }

    auto parsed = CompoundTagVariant::parse(trimmed);
    if (!parsed) {
        return ll::forwardError(parsed.error());
    }

    if (!parsed->is_object()) {
        return ll::makeStringError("Component patch SNBT must be a compound object or bracket list");
    }

    return applyPatchNbt(stack, parsed->get<CompoundTag>());
}

ll::Expected<void> applyPatchJson(ItemStackBase& stack, Json::Value const& patch) {
    if (!patch.isObject()) {
        return ll::makeStringError("Component patch JSON must be an object");
    }

    auto converted = nbt::fromJson(patch);
    if (!converted) {
        return ll::forwardError(converted.error());
    }

    if (!converted->is_object()) {
        return ll::makeStringError("Component patch JSON must convert to a compound object");
    }

    return applyPatchNbt(stack, converted->get<CompoundTag>());
}

ll::Expected<ItemStack> createItemStack(std::string_view itemId, int count, int aux, std::string_view patchSnbt) {
    auto const trimmedId = nbt::trimWhitespace(itemId);
    if (trimmedId.empty()) {
        return ll::makeStringError("Item identifier must not be empty");
    }

    if (count <= 0 || count > 255) {
        return ll::makeStringError(fmt::format("Item count must be in range 1..255 (got {})", count));
    }

    ItemStack stack;
    stack.reinit(trimmedId, 1, aux);
    if (stack.isNull()) {
        return ll::makeStringError(fmt::format("Unknown or empty item '{}'", trimmedId));
    }

    if (!nbt::trimWhitespace(patchSnbt).empty()) {
        if (auto res = applyPatchSnbt(stack, patchSnbt); !res) {
            return ll::forwardError(res.error());
        }
    }

    stack.set(count);
    return stack;
}

ll::Expected<ItemStack>
giveItem(Player& player, std::string_view itemId, int count, int aux, std::string_view patchSnbt) {
    if (count <= 0) {
        return ll::makeStringError(fmt::format("Item count must be positive (got {})", count));
    }

    auto templateStack = createItemStack(itemId, 1, aux, patchSnbt);
    if (!templateStack) {
        return ll::forwardError(templateStack.error());
    }

    int effectiveMax = 64;
    {
        ActiveItemStackGuard const guard(&*templateStack);
        effectiveMax = std::clamp<int>(static_cast<int>(templateStack->getMaxStackSize()), 1, 255);
    }

    int remaining = count;
    while (remaining > 0) {
        int const chunkCount = std::min(remaining, effectiveMax);
        ItemStack chunk{*templateStack};
        chunk.set(chunkCount);

        player.add(chunk);
        if (!chunk.isNull() && chunk.mCount > 0 && !player.isClientSide()) {
            player.drop(chunk, false);
        }

        remaining -= chunkCount;
    }

    player.sendInventory(false);

    templateStack->set(std::min(count, effectiveMax));
    return std::move(*templateStack);
}

ItemComponentBuilder::ItemComponentBuilder(ItemStackBase& stack) : mStack(&stack) {}

ItemComponentBuilder& ItemComponentBuilder::setNbt(std::string_view id, CompoundTagVariant const& raw) {
    if (!mError) {
        setPatchValue(mPatch, id, raw);
    }

    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::setSnbt(std::string_view id, std::string_view snbtValue) {
    if (mError) {
        return *this;
    }

    auto const trimmed = nbt::trimWhitespace(snbtValue);
    if (trimmed.empty()) {
        mError = "Component SNBT value must not be empty";
        return *this;
    }

    auto parsed = CompoundTagVariant::parse(trimmed);
    if (!parsed) {
        mError = parsed.error().message();
        return *this;
    }

    setPatchValue(mPatch, id, std::move(*parsed));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::setJson(std::string_view id, Json::Value const& jsonValue) {
    if (mError) {
        return *this;
    }

    auto converted = nbt::fromJson(jsonValue);
    if (!converted) {
        mError = converted.error().message();
        return *this;
    }

    setPatchValue(mPatch, id, std::move(*converted));
    return *this;
}

ItemComponentBuilder& ItemComponentBuilder::remove(std::string_view id) {
    if (!mError) {
        std::string_view stripped = id;
        if (stripped.starts_with('!')) {
            stripped.remove_prefix(1);
        }

        std::string const key = canonicalBuilderKey(stripped);
        mPatch.mTags.erase(key);
        mPatch["!" + key] = CompoundTagVariant{ByteTag{1}};
    }

    return *this;
}

void ItemComponentBuilder::setEncoded(std::string_view id, ll::Expected<CompoundTagVariant> encoded) {
    if (mError) {
        return;
    }

    if (!encoded) {
        mError = encoded.error().message();
        return;
    }

    setPatchValue(mPatch, id, std::move(*encoded));
}

ll::Expected<void> ItemComponentBuilder::apply() {
    if (mError) {
        return ll::makeStringError(*mError);
    }

    if (!mStack) {
        return ll::makeStringError("ItemComponentBuilder has no target stack");
    }

    return applyPatchNbt(*mStack, mPatch);
}

ItemComponentBuilder edit(ItemStackBase& stack) { return ItemComponentBuilder{stack}; }

} // namespace companion::api
