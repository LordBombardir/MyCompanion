#include "companion/component/types/ContainerLootComponent.h"

#include "companion/component/behavior/Container/ContainerItemData.h"
#include "companion/component/util/Identifier.h"
#include "companion/component/util/NbtUtils.h"

#include <limits>

namespace companion {

static ll::Expected<std::string> nativeLootPath(std::string name) {
    if (!Identifier::isValid(name)) return ll::makeStringError("loot_table: invalid Bedrock loot table path");
    if (auto colon = name.find(':'); colon != std::string::npos) {
        auto ns   = name.substr(0, colon);
        auto path = name.substr(colon + 1);

        name = ns == "minecraft" ? path : ns + "/" + path;
    }

    std::string_view path(name);

    if (path.starts_with("loot_tables/")) path.remove_prefix(12);
    if (path.ends_with(".json")) path.remove_suffix(5);
    if (path.empty()) return ll::makeStringError("loot_table: path must not be empty");

    std::string_view remaining(path);
    while (!remaining.empty()) {
        auto slash = remaining.find('/');
        auto part  = remaining.substr(0, slash);

        if (part.empty() || part == "." || part == "..") {
            return ll::makeStringError("loot_table: expected a relative path without dot segments");
        }

        if (slash == std::string_view::npos) break;

        remaining.remove_prefix(slash + 1);
        if (remaining.empty()) return ll::makeStringError("loot_table: trailing slash is not allowed");
    }

    return "loot_tables/" + std::string(path) + ".json";
}

ll::Expected<CompoundTagVariant> ContainerLootComponent::normalize(CompoundTagVariant const& raw) const {
    if (!raw.is_object()) return ll::makeStringError("expected a container_loot compound");

    auto const& tag = raw.get<CompoundTag>();
    for (auto const& [key, value] : tag.mTags) {
        if (key != "loot_table" && key != "seed") {
            return ll::makeStringError("container_loot: unknown field " + key);
        }
    }

    auto const* table = nbt::find(tag, "loot_table");
    if (!table || !table->is_string()) return ll::makeStringError("loot_table: a string is required");

    auto path = nativeLootPath(table->get<StringTag>());
    if (!path) return ll::forwardError(path.error());

    int seed = 0;
    if (auto const* rawSeed = nbt::find(tag, "seed")) {
        auto parsed = nbt::toInt(*rawSeed, "seed", std::numeric_limits<int>::min(), std::numeric_limits<int>::max());
        if (!parsed) return ll::forwardError(parsed.error());

        seed = *parsed;
    }

    CompoundTag result;
    result["loot_table"] = std::move(*path);
    result["seed"]       = seed;

    return CompoundTagVariant{std::move(result)};
}

void ContainerLootComponent::apply(ItemStackBase& stack, CompoundTagVariant const& value) const {
    auto const& data  = value.get<CompoundTag>();
    auto const* table = nbt::find(data, "loot_table");
    auto const* seed  = nbt::find(data, "seed");
    if (!table || !seed) return;

    ItemComponent::apply(stack, value);
    ContainerItemData::set(stack, "LootTable", *table);
    ContainerItemData::set(stack, "LootTableSeed", *seed);
}

void ContainerLootComponent::remove(ItemStackBase& stack) const {
    ItemComponent::remove(stack);
    ContainerItemData::erase(stack, "LootTable");
    ContainerItemData::erase(stack, "LootTableSeed");
}

std::optional<ContainerLoot> ContainerLootComponent::get(ItemStackBase const& stack) {
    auto const* table = ContainerItemData::get(stack, "LootTable");
    if (!table || !table->is_string()) return std::nullopt;

    auto const* seed = ContainerItemData::get(stack, "LootTableSeed");

    auto number = seed ? nbt::asInteger(*seed) : std::optional<std::int64_t>{0};
    if (!number || *number < std::numeric_limits<int>::min() || *number > std::numeric_limits<int>::max()) {
        return std::nullopt;
    }

    return ContainerLoot{table->get<StringTag>(), static_cast<int>(*number)};
}

CompoundTagVariant ContainerLoot::toNbt() const {
    CompoundTag result;
    result["loot_table"] = mLootTable;
    result["seed"]       = IntTag{mSeed};
    return CompoundTagVariant{std::move(result)};
}

std::optional<CompoundTagVariant> ContainerLootComponent::readValue(ItemStackBase const& stack) const {
    auto loot = get(stack);
    if (!loot) return ItemComponent::readValue(stack);

    return loot->toNbt();
}

bool ContainerLootComponent::matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const {
    if (!expected.is_object()) return false;

    auto const& data    = expected.get<CompoundTag>();
    auto const* table   = nbt::find(data, "loot_table");
    auto const* rawSeed = nbt::find(data, "seed");

    auto seed   = rawSeed ? nbt::asInteger(*rawSeed) : std::nullopt;
    auto actual = get(stack);
    return actual && table && table->is_string() && seed && actual->mLootTable == table->get<StringTag>()
        && actual->mSeed == *seed;
}

} // namespace companion
