#include "companion/component/types/ProfileComponent.h"

#include "companion/component/behavior/Profile/ProfileSnapshot.h"
#include "companion/component/util/Identifier.h"
#include "companion/component/util/NbtUtils.h"

#include <fmt/format.h>
#include <mc/deps/nbt/IntArrayTag.h>
#include <mc/platform/UUID.h>

#include <bit>
#include <limits>

namespace companion {

namespace {

ll::Expected<IntArrayTag> normalizeUuid(CompoundTagVariant const& raw) {
    IntArrayTag parts;
    if (raw.is_string()) {
        auto parsed = mce::UUID::tryFromString(raw.get<StringTag>());
        if (!parsed) {
            return ll::makeStringError("id: expected a UUID string or four integers");
        }

        auto const  text = parsed->asString();
        std::string hex;
        for (char c : text) {
            if (c != '-') {
                hex += c;
            }
        }

        for (size_t i = 0; i < 4; ++i) {
            auto bits = static_cast<uint32_t>(std::stoul(hex.substr(i * 8, 8), nullptr, 16));
            parts.push_back(std::bit_cast<int32_t>(bits));
        }
    } else if (raw.getId() == Tag::IntArray) {
        parts = raw.get<IntArrayTag>();
    } else if (raw.is_array()) {
        for (auto const& value : raw.get<ListTag>()) {
            auto part =
                nbt::toInt(value, "id", std::numeric_limits<int32_t>::min(), std::numeric_limits<int32_t>::max());
            if (!part) {
                return ll::forwardError(part.error());
            }

            parts.push_back(*part);
        }
    } else {
        return ll::makeStringError("id: expected a UUID string or four integers");
    }

    if (parts.size() != 4) {
        return ll::makeStringError("id: expected exactly four integers");
    }

    return parts;
}

std::string uuidString(IntArrayTag const& parts) {
    auto const a = static_cast<uint32_t>(parts[0]);
    auto const b = static_cast<uint32_t>(parts[1]);
    auto const c = static_cast<uint32_t>(parts[2]);
    auto const d = static_cast<uint32_t>(parts[3]);
    return fmt::format("{:08x}-{:04x}-{:04x}-{:04x}-{:04x}{:08x}", a, b >> 16, b & 0xffff, c >> 16, c & 0xffff, d);
}

std::optional<std::string> stringField(CompoundTag const& tag, std::string_view key) {
    auto const* field = nbt::find(tag, key);
    if (!field || !field->is_string()) {
        return std::nullopt;
    }

    return field->get<StringTag>();
}

} // namespace

ll::Expected<CompoundTagVariant> ProfileComponent::normalize(CompoundTagVariant const& raw) const {
    CompoundTag input;
    if (raw.is_string()) {
        input["name"] = raw;
    } else if (raw.is_object()) {
        input = raw.get<CompoundTag>();
    } else {
        return ll::makeStringError("expected a username string or profile compound");
    }

    CompoundTag result;
    for (auto const& [key, value] : input) {
        if (key == "name") {
            if (!value.is_string()) {
                return ll::makeStringError("name: expected a string");
            }

            auto const& name = value.get<StringTag>();
            if (name.size() > 16) {
                return ll::makeStringError("name: maximum length is 16");
            }

            for (unsigned char c : name) {
                if (c < 0x21 || c > 0x7e) {
                    return ll::makeStringError("name: expected non-whitespace printable ASCII");
                }
            }

            result[key] = value;
        } else if (key == "id") {
            auto id = normalizeUuid(value);
            if (!id) {
                return ll::forwardError(id.error());
            }

            result[key] = CompoundTagVariant(std::move(*id));
        } else if (key == "sync") {
            auto sync = nbt::toBool(value, "sync");
            if (!sync) {
                return ll::forwardError(sync.error());
            }

            result[key] = *sync;
        } else if (key == "properties") {
            if (!value.is_array()) {
                return ll::makeStringError("properties: expected a list");
            }

            std::vector<CompoundTagVariant> properties;
            for (auto const& property : value.get<ListTag>()) {
                if (!property.is_object()) {
                    return ll::makeStringError("properties: expected compound entries");
                }

                auto const& entry = property.get<CompoundTag>();
                auto const  name  = stringField(entry, "name");
                auto const  data  = stringField(entry, "value");
                if (!name || *name != "textures" || !data) {
                    return ll::makeStringError("property: expected name:'textures' and a string value");
                }

                for (auto const& [field, fieldValue] : entry) {
                    if (field != "name" && field != "value" && field != "signature") {
                        return ll::makeStringError(fmt::format("property: unknown field '{}'", field));
                    }

                    if (!fieldValue.is_string()) {
                        return ll::makeStringError(fmt::format("property.{}: expected a string", field));
                    }
                }

                properties.emplace_back(property);
            }

            if (!properties.empty()) {
                result[key] = CompoundTagVariant(ListTag(std::move(properties)));
            }
        } else if (key == "texture" || key == "cape" || key == "elytra" || key == "model") {
            if (!value.is_string()) {
                return ll::makeStringError(fmt::format("{}: expected a string", key));
            }

            auto const& text = value.get<StringTag>();
            if (key == "model") {
                if (text != "wide" && text != "slim") {
                    return ll::makeStringError("model: expected 'wide' or 'slim'");
                }
            } else if (!Identifier::isValid(text)) {
                return ll::makeStringError(fmt::format("{}: invalid resource identifier", key));
            }

            // Resource-pack overrides are preserved in NBT, but are not resolved or rendered.
            result[key] = value;
        } else {
            return ll::makeStringError(fmt::format("unknown field '{}'", key));
        }
    }

    return CompoundTagVariant(std::move(result));
}

std::optional<Profile> ProfileComponent::get(ItemStackBase const& stack) {
    auto const* raw = read(stack, kId);
    return raw ? decode(*raw) : std::nullopt;
}

void ProfileComponent::apply(ItemStackBase& stack, CompoundTagVariant const& value) const {
    ItemComponent::apply(stack, ProfileSnapshot::prepare(value));
}

std::optional<Profile> ProfileComponent::decode(CompoundTagVariant const& value) {
    if (!value.is_object()) {
        return std::nullopt;
    }

    auto const& tag = value.get<CompoundTag>();

    Profile result;
    result.mName  = stringField(tag, "name");
    result.mModel = stringField(tag, "model");
    if (auto const* field = nbt::find(tag, "sync")) {
        auto sync = nbt::toBool(*field, "sync");
        if (!sync) {
            return std::nullopt;
        }
        result.mSync = *sync;
    }
    if (auto const* id = nbt::find(tag, "id");
        id && id->getId() == Tag::IntArray && id->get<IntArrayTag>().size() == 4) {
        result.mId = uuidString(id->get<IntArrayTag>());
    }

    if (auto const* properties = nbt::find(tag, "properties"); properties && properties->is_array()) {
        for (auto const& property : properties->get<ListTag>()) {
            if (!property.is_object()) {
                continue;
            }

            auto const& entry = property.get<CompoundTag>();

            auto name  = stringField(entry, "name");
            auto value = stringField(entry, "value");
            if (name && value && *name == "textures") {
                result.mProperties.push_back({*name, *value, stringField(entry, "signature")});
            }
        }
    }

    return result;
}

CompoundTag ProfileComponent::encode(Profile const& profile) {
    CompoundTag result;
    if (profile.mName) {
        result["name"] = *profile.mName;
    }

    if (profile.mId) {
        result["id"] = *profile.mId;
    }

    if (profile.mModel) {
        result["model"] = *profile.mModel;
    }

    if (!profile.mSync) {
        result["sync"] = false;
    }

    std::vector<CompoundTagVariant> properties;
    for (auto const& property : profile.mProperties) {
        CompoundTag entry;
        entry["name"]  = property.mName;
        entry["value"] = property.mValue;

        if (property.mSignature) {
            entry["signature"] = *property.mSignature;
        }

        properties.emplace_back(std::move(entry));
    }

    if (!properties.empty()) {
        result["properties"] = CompoundTagVariant(ListTag(std::move(properties)));
    }

    return result;
}

} // namespace companion
