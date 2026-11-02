#include "companion/component/ComponentInputCodec.h"
#include "companion/component/ComponentPatch.h"
#include "companion/component/ComponentRegistry.h"
#include "companion/component/ComponentStorage.h"
#include "companion/component/util/NbtUtils.h"

#include <fmt/format.h>
#include <ll/api/memory/Hook.h>
#include <mc/deps/json/Value.h>
#include <mc/deps/nbt/CompoundTag.h>
#include <mc/world/item/ItemStackBase.h>
#include <string>
#include <string_view>

namespace companion {

namespace {

bool isCompanionComponentKey(std::string_view key) {
    if (key.starts_with('!')) {
        key.remove_prefix(1);
    }

    return ComponentRegistry::getInstance().find(key) != nullptr;
}

} // namespace

LL_AUTO_TYPE_INSTANCE_HOOK(
    ItemStackBaseAddComponentsHook,
    ll::memory::HookPriority::Normal,
    ItemStackBase,
    &ItemStackBase::addComponents,
    bool,
    Json::Value const& root,
    std::string&       errorMsg
) {
    if (!root.isObject()) {
        return origin(root, errorMsg);
    }

    auto typed = ComponentInputCodec::decode(root);
    if (!typed) {
        errorMsg = typed.error().message();
        return false;
    }

    CompoundTag ourPatchTag = std::move(*typed);
    Json::Value vanillaComponents(Json::ValueType::ObjectValue);

    auto const memberNames = root.getMemberNames();
    for (auto const& name : memberNames) {
        Json::Value const& memberVal = root[name];

        if (name == ComponentInputCodec::kTransportKey) {
            continue;
        }

        if (name == ComponentStorage::kComponentsKey || name == "components") {
            if (memberVal.isObject()) {
                for (auto const& innerName : memberVal.getMemberNames()) {
                    auto converted = nbt::fromJson(memberVal[innerName]);
                    if (!converted) {
                        errorMsg = fmt::format("{}: {}", innerName, converted.error().message());
                        return false;
                    }

                    ourPatchTag[innerName] = std::move(*converted);
                }
            }

            continue;
        }

        if (isCompanionComponentKey(name)) {
            auto converted = nbt::fromJson(memberVal);
            if (!converted) {
                errorMsg = fmt::format("{}: {}", name, converted.error().message());
                return false;
            }

            ourPatchTag[name] = std::move(*converted);
        } else {
            vanillaComponents[name] = memberVal;
        }
    }

    if (!ourPatchTag.empty()) {
        auto patch = ComponentPatch::parse(ourPatchTag);
        if (!patch) {
            errorMsg = patch.error().message();
            return false;
        }

        patch->applyTo(*this);
    }

    if (!vanillaComponents.empty()) {
        return origin(vanillaComponents, errorMsg);
    }

    return true;
}

} // namespace companion
