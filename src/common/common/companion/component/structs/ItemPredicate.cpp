#include "companion/component/structs/ItemPredicate.h"

#include "companion/component/ComponentRegistry.h"
#include "companion/component/util/Identifier.h"
#include "companion/component/util/NbtUtils.h"

#include <algorithm>

namespace companion {

static constexpr unsigned    MaxPredicateDepth = 16;
static thread_local unsigned sPredicateDepth   = 0;

class PredicateDepth final {
public:
    PredicateDepth() : mEntered(sPredicateDepth < MaxPredicateDepth) {
        if (mEntered) ++sPredicateDepth;
    }
    ~PredicateDepth() {
        if (mEntered) --sPredicateDepth;
    }

    PredicateDepth(PredicateDepth const&)            = delete;
    PredicateDepth& operator=(PredicateDepth const&) = delete;

    [[nodiscard]] bool entered() const { return mEntered; }

private:
    bool mEntered;
};

static ll::Expected<std::string> itemId(CompoundTagVariant const& value) {
    if (!value.is_string() || !Identifier::isValid(value.get<StringTag>())) {
        return ll::makeStringError("lock.items: expected a Bedrock item identifier");
    }

    std::string id = value.get<StringTag>();
    if (id.find(':') == std::string::npos) {
        id = "minecraft:" + id;
    }

    return id;
}

static ll::Expected<int> countBound(CompoundTagVariant const& value) {
    if (!value.is_number_integer()) {
        return ll::makeStringError("lock.count: expected a non-negative integer");
    }

    return nbt::toInt(value, "lock.count", 0, std::numeric_limits<int>::max());
}

ll::Expected<ItemPredicate> ItemPredicate::parse(CompoundTagVariant const& raw, bool normalizeComponents) {
    PredicateDepth const depth;
    if (!depth.entered()) return ll::makeStringError("lock: at most 16 nested item predicates are supported");

    if (!raw.is_object()) return ll::makeStringError("lock: expected an item predicate compound");

    auto const& tag = raw.get<CompoundTag>();
    for (auto const& [key, value] : tag.mTags) {
        if (key != "items" && key != "count" && key != "components" && key != "predicates") {
            return ll::makeStringError("lock: unknown item predicate field " + key);
        }
    }

    ItemPredicate result;
    if (auto const* items = nbt::find(tag, "items")) {
        if (items->is_string() && items->get<StringTag>().starts_with('#')) {
            std::string id = items->get<StringTag>().substr(1);
            if (!Identifier::isValid(id)) return ll::makeStringError("lock.items: invalid Bedrock item tag");

            if (id.find(':') == std::string::npos) id = "minecraft:" + id;

            result.mItemTag = std::move(id);
        } else {
            result.mItems.emplace();
            if (items->is_string()) {
                auto id = itemId(*items);
                if (!id) return ll::forwardError(id.error());

                result.mItems->push_back(std::move(*id));
            } else if (items->is_array()) {
                auto const& list = items->get<ListTag>();
                if (list.size() > 1024) {
                    return ll::makeStringError("lock.items: at most 1024 item IDs are supported");
                }

                for (auto const& value : list) {
                    auto id = itemId(value);
                    if (!id) return ll::forwardError(id.error());

                    if (std::find(result.mItems->begin(), result.mItems->end(), *id) == result.mItems->end()) {
                        result.mItems->push_back(std::move(*id));
                    }
                }
            } else {
                return ll::makeStringError("lock.items: expected an item ID, ID list or #Bedrock tag");
            }
        }
    }

    if (auto const* count = nbt::find(tag, "count")) {
        result.mCount = CountRange{};
        if (count->is_object()) {
            for (auto const& [key, value] : count->get<CompoundTag>().mTags) {
                if (key != "min" && key != "max") return ll::makeStringError("lock.count: unknown bound " + key);

                auto bound = countBound(value);
                if (!bound) return ll::forwardError(bound.error());

                (key == "min" ? result.mCount->mMin : result.mCount->mMax) = *bound;
            }
        } else {
            auto bound = countBound(*count);
            if (!bound) return ll::forwardError(bound.error());

            result.mCount->mMin = result.mCount->mMax = *bound;
        }

        if (result.mCount->mMin > result.mCount->mMax) {
            return ll::makeStringError("lock.count: min must not exceed max");
        }
    }

    if (auto const* components = nbt::find(tag, "components")) {
        if (!components->is_object()) return ll::makeStringError("lock.components: expected a compound");

        for (auto const& [key, value] : components->get<CompoundTag>().mTags) {
            auto const* component = ComponentRegistry::getInstance().find(key);
            if (!component) {
                return ll::makeStringError("lock.components: unknown component " + key);
            }

            auto const id = component->getId();
            if (nbt::find(result.mComponents, id))
                return ll::makeStringError("lock.components: duplicate component " + std::string(id));
            if (normalizeComponents) {
                auto canonical = component->normalize(value);
                if (!canonical) {
                    return ll::forwardError(canonical.error());
                }

                result.mComponents[id] = std::move(*canonical);
            } else result.mComponents[id] = value;
        }
    }

    if (auto const* predicates = nbt::find(tag, "predicates")) {
        if (!predicates->is_object()) return ll::makeStringError("lock.predicates: expected a compound");
        for (auto const& [key, value] : predicates->get<CompoundTag>().mTags) {
            auto const id = ComponentRegistry::normalizeId(key);
            if (!id || *id != "custom_data") {
                return ll::makeStringError("lock.predicates: unsupported Bedrock sub-predicate " + key);
            }

            if (result.mCustomData) return ll::makeStringError("lock.predicates: duplicate custom_data predicate");
            if (!value.is_object()) return ll::makeStringError("lock.predicates.custom_data: expected a compound");

            result.mCustomData = value.get<CompoundTag>();
        }
    }

    return result;
}

CompoundTag ItemPredicate::toNbt() const {
    CompoundTag tag;
    if (mItemTag) {
        tag["items"] = "#" + *mItemTag;
    } else if (mItems) {
        std::vector<CompoundTagVariant> items;
        for (auto const& id : *mItems) {
            items.push_back(StringTag{id});
        }

        tag["items"] = ListTag{std::move(items)};
    }

    if (mCount) {
        if (mCount->mMin == mCount->mMax) {
            tag["count"] = mCount->mMin;
        } else {
            CompoundTag bounds;
            bounds["min"] = mCount->mMin;
            bounds["max"] = mCount->mMax;
            tag["count"]  = std::move(bounds);
        }
    }

    if (!mComponents.mTags.empty()) {
        CompoundTag components;
        for (auto const& [id, value] : mComponents.mTags) {
            components["minecraft:" + id] = value;
        }

        tag["components"] = std::move(components);
    }

    if (mCustomData) {
        CompoundTag predicates;
        predicates["minecraft:custom_data"] = *mCustomData;
        tag["predicates"]                   = std::move(predicates);
    }

    return tag;
}

} // namespace companion
