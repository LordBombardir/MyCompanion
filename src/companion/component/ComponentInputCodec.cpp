#include "companion/component/ComponentInputCodec.h"

#include "companion/component/ComponentRegistry.h"
#include "companion/component/util/NbtUtils.h"

#include <mc/deps/json/ValueType.h>
#include <mc/deps/nbt/CompoundTagVariant.h>

namespace companion {

namespace {

bool isRegistered(std::string_view key) {
    if (key.starts_with('!')) key.remove_prefix(1);
    return ComponentRegistry::getInstance().contains(key);
}

} // namespace

Json::Value ComponentInputCodec::encode(CompoundTag const& components) {
    Json::Value result(Json::ValueType::ObjectValue);

    CompoundTag typed;
    for (auto const& [key, value] : components.mTags) {
        if (isRegistered(key)) {
            typed[key] = value;
        } else {
            result[key] = nbt::toJson(value);
        }
    }

    if (!typed.empty()) {
        result[std::string(kTransportKey)] = typed.toSnbt(SnbtFormat::Minimize);
    }

    return result;
}

ll::Expected<CompoundTag> ComponentInputCodec::decode(Json::Value const& root) {
    auto const key = std::string(kTransportKey);
    if (!root.isMember(key)) return CompoundTag{};

    auto const& value = root[key];
    if (!value.isString()) {
        return ll::makeStringError("component_snbt: expected an SNBT string");
    }

    auto parsed = CompoundTagVariant::parse(value.asString(""));
    if (!parsed) return ll::forwardError(parsed.error());

    if (!parsed->is_object()) {
        return ll::makeStringError("component_snbt: expected a compound");
    }

    auto result = parsed->get<CompoundTag>();
    for (auto const& [id, tag] : result.mTags) {
        if (!isRegistered(id)) {
            return ll::makeStringError("component_snbt: unknown component " + id);
        }
    }

    return result;
}

} // namespace companion
