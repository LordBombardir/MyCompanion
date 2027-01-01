#include "companion/component/types/EnchantmentsComponent.h"

#include "companion/component/behavior/Enchantments/EnchantmentId.h"
#include "companion/component/util/NbtUtils.h"

#include <mc/world/item/ItemStackBase.h>

#include <fmt/format.h>

namespace companion {

static ll::Expected<CompoundTagVariant> encodeEnchantments(Enchantments const& value, bool skipUnknown) {
    CompoundTag result;
    for (auto const& [type, level] : value.mLevels) {
        auto const name = EnchantmentId::name(type);
        if (name.empty()) {
            if (skipUnknown) {
                continue;
            }

            return ll::makeStringError(fmt::format("Unknown enchantment type {}", static_cast<int>(type)));
        }

        result["minecraft:" + std::string{name}] = IntTag{level};
    }

    return CompoundTagVariant{std::move(result)};
}

ll::Expected<CompoundTagVariant> Enchantments::toNbt() const { return encodeEnchantments(*this, false); }

ll::Expected<CompoundTagVariant> EnchantmentsComponent::normalize(CompoundTagVariant const& raw) const {
    if (!raw.is_object()) return ll::makeStringError("expected a map of enchantment ids to levels");

    CompoundTag result;
    for (auto const& [key, value] : raw.get<CompoundTag>().mTags) {
        auto id = EnchantmentId::fromName(key);
        if (!id) return ll::makeStringError("unknown Bedrock enchantment: " + key);

        auto level = nbt::toInt(value, key, 0, 255);
        if (!level) return ll::forwardError(level.error());

        auto name = "minecraft:" + std::string(EnchantmentId::name(*id));
        if (result.mTags.contains(name)) return ll::makeStringError("duplicate enchantment: " + name);

        result[name] = *level;
    }

    return CompoundTagVariant{std::move(result)};
}

void EnchantmentsComponent::apply(ItemStackBase& stack, CompoundTagVariant const& value) const {
    ItemComponent::apply(stack, value);

    auto native = CompoundTagVariant::array();
    for (auto const& [key, level] : value.get<CompoundTag>().mTags) {
        auto id = EnchantmentId::fromName(key);

        int const amount = static_cast<int>(nbt::asInteger(level).value_or(0));
        if (!id || amount == 0) continue;

        CompoundTag entry;
        entry["id"]  = ShortTag{static_cast<short>(*id)};
        entry["lvl"] = ShortTag{static_cast<short>(amount)};
        native.push_back(std::move(entry));
    }

    // The enchanting table rejects even an empty native ench list. Keep the
    // empty component in our tag without marking the stack as already enchanted.
    if (native.get<ListTag>().empty()) stack.mUserData->mTags.erase("ench");
    else (*stack.mUserData)["ench"] = std::move(native);
}

void EnchantmentsComponent::remove(ItemStackBase& stack) const {
    ItemComponent::remove(stack);
    if (stack.mUserData) stack.mUserData->mTags.erase("ench");
}

std::optional<Enchantments> EnchantmentsComponent::get(ItemStackBase const& stack) {
    if (!stack.mUserData) return std::nullopt;

    auto const* native = nbt::find(*stack.mUserData, "ench");
    // Native mechanics may remove ench (for example at a grindstone). Never
    // restore levels from our old component snapshot; absence means no levels.
    if (!native) return read(stack, Id) ? std::optional<Enchantments>{Enchantments{}} : std::nullopt;
    if (!native->is_array()) return std::nullopt;

    Enchantments result;
    for (auto const& value : native->get<ListTag>()) {
        if (!value.is_object()) continue;
        auto const* id    = nbt::find(value.get<CompoundTag>(), "id");
        auto const* level = nbt::find(value.get<CompoundTag>(), "lvl");

        auto number = id ? nbt::asInteger(*id) : std::nullopt;
        auto amount = level ? nbt::asInteger(*level) : std::nullopt;
        if (!number || !amount || *number < 0 || *number >= static_cast<int>(Enchant::Type::NumEnchantments)
            || *amount < 0 || *amount > 32767) {
            continue;
        }

        result.mLevels[static_cast<Enchant::Type>(*number)] = static_cast<int>(*amount);
    }

    return result;
}

std::optional<CompoundTagVariant> EnchantmentsComponent::readValue(ItemStackBase const& stack) const {
    auto const enchantments = get(stack);
    if (!enchantments) return ItemComponent::readValue(stack);

    auto encoded = encodeEnchantments(*enchantments, true);
    if (!encoded) return std::nullopt;

    return std::move(*encoded);
}

bool EnchantmentsComponent::matchesValue(ItemStackBase const& stack, CompoundTagVariant const& expected) const {
    if (!expected.is_object()) return false;

    ll::OrderedMap<Enchant::Type, int> wanted;
    for (auto const& [name, value] : expected.get<CompoundTag>().mTags) {
        auto id    = EnchantmentId::fromName(name);
        auto level = nbt::asInteger(value);

        if (!id || !level || *level < 0 || *level > 255) return false;
        if (*level) wanted[*id] = static_cast<int>(*level);
    }

    auto actual = get(stack);
    if (!actual) {
        if (stack.mUserData && nbt::find(*stack.mUserData, "ench")) return false;
        return wanted.empty();
    }

    phmap::erase_if(actual->mLevels, [](auto const& entry) { return entry.second == 0; });
    return actual->mLevels == wanted;
}

} // namespace companion
