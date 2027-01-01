#include "companion/component/types/ContainerComponent.h"

#include "companion/component/ComponentRegistry.h"
#include "companion/component/behavior/Container/ContainerItemData.h"
#include "companion/component/structs/ItemStackValue.h"
#include "companion/component/util/NbtUtils.h"

#include <ll/api/base/Containers.h>

namespace companion {

static std::optional<std::uint8_t> readNativeSlot(CompoundTag const& item) {
    auto const* raw = nbt::find(item, "Slot");
    if (!raw) return std::nullopt;

    // Bedrock stores the unsigned slot index in an NBT byte, whose C++ value is signed.
    if (raw->getId() == Tag::Byte) return static_cast<std::uint8_t>(raw->get<ByteTag>().data);

    auto const index = nbt::asInteger(*raw);
    if (!index || *index < 0 || *index > 255) return std::nullopt;

    return static_cast<std::uint8_t>(*index);
}

ll::Expected<CompoundTagVariant> ContainerComponent::normalize(CompoundTagVariant const& raw) const {
    if (!raw.is_array() || raw.get<ListTag>().size() > 256) {
        return ll::makeStringError("container: expected at most 256 slot/item entries");
    }

    auto result = CompoundTagVariant::array();

    ll::OrderedSet<int> slots;
    for (auto const& entry : raw.get<ListTag>()) {
        if (!entry.is_object()) return ll::makeStringError("container: expected a slot/item compound");

        auto const& data = entry.get<CompoundTag>();
        for (auto const& [key, value] : data.mTags) {
            if (key != "slot" && key != "item") {
                return ll::makeStringError("container: unknown field " + key);
            }
        }

        auto const* slot = nbt::find(data, "slot");
        auto const* item = nbt::find(data, "item");

        if (!slot || !item) return ll::makeStringError("container: slot and item are required");

        auto index = nbt::toInt(*slot, "slot", 0, 255);
        if (!index) return ll::forwardError(index.error());

        if (!slots.insert(*index).second) return ll::makeStringError("container: duplicate slot");

        auto stack = ItemStackValue::parse(*item);
        if (!stack) return ll::forwardError(stack.error());

        CompoundTag normalized;
        normalized["slot"] = *index;
        normalized["item"] = stack->toNbt();

        result.push_back(std::move(normalized));
    }

    return result;
}

void ContainerComponent::apply(ItemStackBase& stack, CompoundTagVariant const& value) const {
    auto native = CompoundTagVariant::array();
    for (auto const& entry : value.get<ListTag>()) {
        auto const& data = entry.get<CompoundTag>();

        auto const* item = nbt::find(data, "item");
        auto const* slot = nbt::find(data, "slot");
        if (!item || !slot) return;

        auto description = ItemStackValue::readNormalized(*item);
        if (!description) return;

        auto saved = description->toBedrockNbt();
        if (!saved) return;

        (*saved)["Slot"] = ByteTag{static_cast<std::uint8_t>(*nbt::asInteger(*slot))};
        native.push_back(std::move(*saved));
    }

    ItemComponent::apply(stack, value);
    ContainerItemData::set(stack, "Items", std::move(native));
}

void ContainerComponent::remove(ItemStackBase& stack) const {
    ItemComponent::remove(stack);
    ContainerItemData::erase(stack, "Items");
}

std::optional<ContainerContents> ContainerComponent::get(ItemStackBase const& stack) {
    auto const* items = ContainerItemData::get(stack, "Items");
    if (!items || !items->is_array()) return std::nullopt;

    ContainerContents result;
    for (auto const& value : items->get<ListTag>()) {
        if (!value.is_object()) continue;

        auto const& tag  = value.get<CompoundTag>();
        auto const  slot = readNativeSlot(tag);
        if (!slot) continue;

        auto item = ItemStack::fromTag(tag);
        if (!item.isNull()) {
            result.mItems[*slot] = std::move(item);
        }
    }

    return result;
}

std::optional<CompoundTagVariant> ContainerComponent::readValue(ItemStackBase const& stack) const {
    if (auto const* items = ContainerItemData::get(stack, "Items")) return *items;
    return ItemComponent::readValue(stack);
}

bool ContainerComponent::matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const {
    auto const* native = ContainerItemData::get(stack, "Items");
    if (!native || !native->is_array() || !expected.is_array()) return false;

    auto const& items  = native->get<ListTag>();
    auto const& wanted = expected.get<ListTag>();
    if (items.size() != wanted.size() || items.size() > 256) return false;

    // Slot order is an encoding detail. Invalid/duplicate native entries must
    // not disappear through the best-effort display accessor and grant access.
    ll::OrderedMap<std::uint8_t, ItemStack> contents;
    for (auto const& entry : items) {
        if (!entry.is_object()) return false;
        auto const& data = entry.get<CompoundTag>();

        auto const slot = readNativeSlot(data);
        if (!slot) return false;

        auto item = ItemStack::fromTag(data);
        if (item.isNull() || !contents.emplace(*slot, std::move(item)).second) return false;
    }

    for (auto const& entry : wanted) {
        if (!entry.is_object()) return false;

        auto const& data = entry.get<CompoundTag>();

        auto const* rawSlot = nbt::find(data, "slot");
        auto const* rawItem = nbt::find(data, "item");

        auto slot = rawSlot ? nbt::asInteger(*rawSlot) : std::nullopt;
        if (!slot || *slot < 0 || *slot > 255 || !rawItem) return false;

        auto found = contents.find(static_cast<std::uint8_t>(*slot));
        if (found == contents.end()) return false;

        auto description = ItemStackValue::readNormalized(*rawItem);
        if (!description) return false;

        auto item = description->createStack();
        if (!item) return false;

        auto& actual = found->second;
        // Native contents can change while their original component snapshot
        // remains in item NBT. Verify effective values first, then canonicalize
        // those values on this private decoded copy for native stack equality.
        for (auto const& [id, value] : description->mComponents.mTags) {
            if (std::string_view(id).starts_with('!')) continue;
            auto const* component = ComponentRegistry::getInstance().find(id);

            if (!component || !component->matchesValue(actual, value)) return false;
            component->apply(actual, value);
        }

        if (actual.mCount != item->mCount || !actual.matchesItem(*item) || !actual.hasSameUserData(*item)) {
            return false;
        }

        contents.erase(found);
    }

    return contents.empty();
}

} // namespace companion
