#include "companion/component/structs/ItemStackValue.h"

#include "companion/component/ComponentRegistry.h"
#include "companion/component/util/Identifier.h"
#include "companion/component/util/NbtUtils.h"

#include <ll/api/base/Containers.h>
#include <mc/world/item/SaveContext.h>

namespace companion {

static constexpr unsigned    MaxItemStackNesting       = 16;
static thread_local unsigned sItemStackValidationDepth = 0;
static thread_local unsigned sItemStackCreationDepth   = 0;

class ItemStackDepthGuard final {
public:
    explicit ItemStackDepthGuard(unsigned& depth) : mDepth(depth), mEntered(depth < MaxItemStackNesting) {
        if (mEntered) ++mDepth;
    }

    ~ItemStackDepthGuard() {
        if (mEntered) --mDepth;
    }

    ItemStackDepthGuard(ItemStackDepthGuard const&)            = delete;
    ItemStackDepthGuard& operator=(ItemStackDepthGuard const&) = delete;

    [[nodiscard]] bool entered() const { return mEntered; }

private:
    unsigned& mDepth;
    bool      mEntered;
};

static ll::Expected<ItemStackValue> readFields(CompoundTagVariant const& raw, bool normalize) {
    if (!raw.is_object()) return ll::makeStringError("item: expected a compound with id/count/components");

    auto const& tag = raw.get<CompoundTag>();
    for (auto const& [key, value] : tag.mTags) {
        if (key != "id" && key != "count" && key != "data" && key != "components") {
            return ll::makeStringError("item: unknown field " + key);
        }
    }

    auto const* id = nbt::find(tag, "id");
    if (!id || !id->is_string() || !Identifier::isValid(id->get<StringTag>())) {
        return ll::makeStringError("item.id: expected a Bedrock item identifier");
    }

    ItemStackValue result;
    result.mId = id->get<StringTag>();

    if (result.mId.find(':') == std::string::npos) result.mId = "minecraft:" + result.mId;
    if (auto const* count = nbt::find(tag, "count")) {
        auto value = nbt::toInt(*count, "item.count", 1, 255);
        if (!value) {
            return ll::forwardError(value.error());
        }

        result.mCount = *value;
    }

    if (auto const* data = nbt::find(tag, "data")) {
        auto value = nbt::toInt(*data, "item.data", 0, 32767);
        if (!value) {
            return ll::forwardError(value.error());
        }

        result.mData = *value;
    }

    if (auto const* components = nbt::find(tag, "components")) {
        if (!components->is_object()) {
            return ll::makeStringError("item.components: expected a compound");
        }

        ll::OrderedSet<std::string> seen;
        for (auto const& [key, value] : components->get<CompoundTag>().mTags) {
            std::string_view name = key;

            bool const remove = name.starts_with('!');
            if (remove) name.remove_prefix(1);

            auto const* component = ComponentRegistry::getInstance().find(name);
            if (!component) return ll::makeStringError("item.components: unknown component " + key);

            std::string canonical(component->getId());
            if (!seen.insert(canonical).second) {
                return ll::makeStringError("item.components: conflicting declarations of " + canonical);
            }

            canonical = (remove ? "!minecraft:" : "minecraft:") + canonical;
            if (remove) {
                result.mComponents[canonical] = CompoundTagVariant::object();
            } else if (normalize) {
                auto normalized = component->normalize(value);
                if (!normalized) {
                    return ll::forwardError(normalized.error());
                }

                result.mComponents[canonical] = std::move(*normalized);
            } else {
                result.mComponents[canonical] = value;
            }
        }
    }

    return result;
}

ll::Expected<ItemStackValue> ItemStackValue::parse(CompoundTagVariant const& raw) {
    ItemStackDepthGuard guard(sItemStackValidationDepth);
    if (!guard.entered()) return ll::makeStringError("item: nested components exceed 16 item levels");

    auto result = readFields(raw, true);
    if (!result) return ll::forwardError(result.error());

    auto native = result->createStack();
    if (!native) return ll::forwardError(native.error());

    return result;
}

ll::Expected<ItemStackValue> ItemStackValue::readNormalized(CompoundTagVariant const& raw) {
    return readFields(raw, false);
}

CompoundTag ItemStackValue::toNbt() const {
    CompoundTag result;
    result["id"]    = mId;
    result["count"] = mCount;

    if (mData != 0) result["data"] = mData;
    if (!mComponents.empty()) result["components"] = mComponents;

    return result;
}

ll::Expected<ItemStack> ItemStackValue::createStack() const {
    ItemStackDepthGuard guard(sItemStackCreationDepth);
    if (!guard.entered()) return ll::makeStringError("item: nested stack creation exceeds 16 item levels");

    ItemStack result;
    result.reinit(mId, 1, mData);

    if (result.isNull()) return ll::makeStringError("item.id: unknown or empty Bedrock item " + mId);
    for (auto const& [key, value] : mComponents.mTags) {
        std::string_view name = key;

        bool const remove = name.starts_with('!');
        if (remove) name.remove_prefix(1);

        auto const* component = ComponentRegistry::getInstance().find(name);
        if (!component) return ll::makeStringError("item.components: unknown component " + key);

        if (remove) component->remove(result);
        else component->apply(result, value);
    }

    if (mCount < 1 || mCount > result.getMaxStackSize()) {
        return ll::makeStringError("item.count: exceeds this Bedrock stack's maximum");
    }

    result.set(mCount);
    if (result.mCount != mCount) {
        return ll::makeStringError("item.count: native stack did not preserve the requested count");
    }

    return result;
}

ll::Expected<CompoundTag> ItemStackValue::toBedrockNbt() const {
    auto stack = createStack();
    if (!stack) return ll::forwardError(stack.error());

    auto saved = stack->save(SaveContext{});
    if (!saved) return ll::makeStringError("item: could not serialize the native stack");

    return std::move(*saved);
}

} // namespace companion
