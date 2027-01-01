#include "companion/profile/ProfileGeometry.h"

#include <ll/api/base/Containers.h>
#include <mc/deps/json/Reader.h>

#include <array>
#include <cmath>
#include <vector>

namespace companion {

static constexpr char GeometryIdentifier[] = "geometry.mycompanion.profile_head";

static void completeBaseHead(Json::Value& geometry) {
    auto& bones = geometry["bones"];

    unsigned int head = bones.size();
    unsigned int hat  = bones.size();
    for (unsigned int i = 0; i < bones.size(); ++i) {
        auto const name = bones[i]["name"].asString("");
        if (name == "mycompanion_profile_head") {
            head = i;
        } else if (name == "hat") {
            hat = i;
        }
    }

    if (head == bones.size()) {
        return;
    }

    auto const& headNode = bones[head];
    if (headNode["cubes"].size() != 0 || headNode["poly_mesh"]["positions"].size() != 0) {
        return;
    }

    size_t cubeCount = 0;
    for (unsigned int i = 0; i < bones.size(); ++i) {
        auto const& node  = bones[i];
        cubeCount        += node["cubes"].size();
    }

    if (cubeCount >= 1024) {
        return;
    }

    // Derived classic skins may omit boxes inherited from the humanoid model.
    // Persona layers are assembled separately, without this classic fallback.
    auto box = [](bool outer) {
        Json::Value cube(Json::ValueType::ObjectValue);

        for (float value : {-4.0f, 24.0f, -4.0f}) {
            cube["origin"].append(value);
        }
        for (int i = 0; i != 3; ++i) {
            cube["size"].append(8.0f);
        }

        cube["uv"].append(outer ? 32.0f : 0.0f);
        cube["uv"].append(0.0f);
        if (outer) {
            cube["inflate"] = .5f;
        }

        return cube;
    };

    bones[head]["cubes"].append(box(false));
    if (++cubeCount >= 1024) {
        return;
    }

    if (hat == bones.size() && bones.size() <= ProfileGeometry::MaxBones) {
        Json::Value node(Json::ValueType::ObjectValue);
        node["name"]   = "hat";
        node["parent"] = "mycompanion_profile_head";
        node["pivot"]  = bones[head]["pivot"];

        bones.append(std::move(node));
    }

    if (hat < bones.size()) {
        auto const& hatNode = bones[hat];
        if (hatNode["cubes"].size() == 0 && hatNode["poly_mesh"]["positions"].size() == 0) {
            bones[hat]["cubes"].append(box(true));
        }
    }
}

static bool isHead(std::string_view name) {
    return name.size() == 4 && (name[0] == 'h' || name[0] == 'H') && (name[1] == 'e' || name[1] == 'E')
        && (name[2] == 'a' || name[2] == 'A') && (name[3] == 'd' || name[3] == 'D');
}

static bool readVector(Json::Value const& value, std::array<float, 3>& result) {
    if (!value.isArray() || value.size() != 3) {
        return false;
    }

    for (int i = 0; i != 3; ++i) {
        if (!value[i].isNumeric()) {
            return false;
        }
        result[i] = static_cast<float>(value[i].asDouble(0.0));
        if (!std::isfinite(result[i]) || std::abs(result[i]) > 4096) {
            return false;
        }
    }

    return true;
}

static bool translate(Json::Value& object, char const* field, std::array<float, 3> const& pivot) {
    if (!object.isMember(field)) {
        return true;
    }

    std::array<float, 3> point;
    if (!readVector(object[field], point)) {
        return false;
    }

    for (int i = 0; i != 3; ++i) {
        object[field][i] = point[i] - pivot[i] + (i == 1 ? 24.0f : 0.0f);
    }

    return true;
}

static Json::Value const* selectGeometry(Json::Value const& source, std::string_view identifier) {
    if (!source.isObject()) {
        return nullptr;
    }

    if (auto const& list = source["minecraft:geometry"]; list.isArray()) {
        Json::Value const* only = nullptr;
        for (unsigned int i = 0; i < list.size(); ++i) {
            auto const& geometry = list[i];
            if (!geometry.isObject()) {
                continue;
            }

            auto const& description = geometry["description"];
            if (!description.isObject()) {
                continue;
            }

            if (description["identifier"].asString("") == identifier) {
                return &geometry;
            }

            if (list.size() == 1) {
                only = &geometry;
            }
        }

        return only;
    }

    auto const key = std::string(identifier);
    if (!key.empty() && source.isMember(key) && source[key].isObject()) {
        return &source[key];
    }

    // Legacy geometry payloads may contain only one geometry without a resource patch.
    Json::Value const* only = nullptr;
    for (auto const& name : source.getMemberNames()) {
        if (name.starts_with("geometry.") && source[name].isObject()) {
            if (only) {
                return nullptr;
            }
            only = &source[name];
        }
    }

    return only;
}

std::optional<std::string>
ProfileGeometry::extract(Json::Value const& source, std::string_view identifier, bool completeBase) {
    auto const* selected = selectGeometry(source, identifier);
    if (!selected) {
        return std::nullopt;
    }

    auto const& bones = (*selected)["bones"];
    if (!bones.isArray() || bones.size() == 0 || bones.size() > MaxBones) {
        return std::nullopt;
    }

    ll::SmallDenseMap<std::string, Json::Value const*> nodes;
    std::string                                        head;
    for (unsigned int i = 0; i < bones.size(); ++i) {
        auto const& bone = bones[i];
        if (!bone.isObject() || !bone["name"].isString()) {
            return std::nullopt;
        }

        auto name = bone["name"].asString("");
        if (name.empty() || name.size() > 128 || !nodes.emplace(name, &bone).second) {
            return std::nullopt;
        }

        if (isHead(name)) {
            head = name;
        }
    }

    if (head.empty() || nodes.contains("mycompanion_profile_head")) {
        return std::nullopt;
    }

    std::array<float, 3> pivot{};
    if (nodes[head]->isMember("pivot") && !readVector((*nodes[head])["pivot"], pivot)) {
        return std::nullopt;
    }

    auto const& description = (*selected)["description"];
    int const   width =
        description.isObject() ? description["texture_width"].asInt(64) : (*selected)["texturewidth"].asInt(64);
    int const height =
        description.isObject() ? description["texture_height"].asInt(64) : (*selected)["textureheight"].asInt(64);

    if (width <= 0 || height <= 0 || width > 4096 || height > 4096) {
        return std::nullopt;
    }

    Json::Value result(Json::ValueType::ObjectValue);
    result["format_version"] = "1.12.0";

    Json::Value geometry(Json::ValueType::ObjectValue);
    geometry["description"]["identifier"]     = GeometryIdentifier;
    geometry["description"]["texture_width"]  = width;
    geometry["description"]["texture_height"] = height;

    // The renderer animates this synthetic root. Keep the skin's head rest rotation
    // on a child, so setupAnim cannot overwrite it.
    Json::Value root(Json::ValueType::ObjectValue);
    root["name"] = "head";
    root["pivot"].append(0.0f);
    root["pivot"].append(24.0f);
    root["pivot"].append(0.0f);

    geometry["bones"].append(std::move(root));

    size_t cubes = 0;
    for (unsigned int i = 0; i < bones.size(); ++i) {
        auto const& bone     = bones[i];
        auto        name     = bone["name"].asString("");
        auto        ancestor = name;

        ll::SmallDenseSet<std::string> visited;
        while (ancestor != head) {
            if (!visited.insert(ancestor).second) {
                return std::nullopt;
            }

            auto found = nodes.find(ancestor);
            if (found == nodes.end()) {
                break;
            }

            ancestor = (*found->second)["parent"].asString("");
        }

        if (ancestor != head) {
            continue;
        }

        auto copy    = bone;
        copy["name"] = name == head ? "mycompanion_profile_head" : name;

        auto parent    = bone["parent"].asString("");
        copy["parent"] = name == head ? "head" : (parent == head ? "mycompanion_profile_head" : parent);

        if (!copy.isMember("pivot")) {
            copy["pivot"].append(0.0f);
            copy["pivot"].append(0.0f);
            copy["pivot"].append(0.0f);
        }

        if (!translate(copy, "pivot", pivot)) {
            return std::nullopt;
        }

        // Texture meshes refer to pack textures; profile geometry only uses the supplied skin.
        copy.removeMember("texture_meshes");
        if (copy.isMember("cubes")) {
            if (!copy["cubes"].isArray()) {
                return std::nullopt;
            }

            cubes += copy["cubes"].size();
            if (cubes > 1024) {
                return std::nullopt;
            }

            for (unsigned int j = 0; j < copy["cubes"].size(); ++j) {
                auto& cube = copy["cubes"][j];
                if (!cube.isObject() || !translate(cube, "origin", pivot) || !translate(cube, "pivot", pivot)) {
                    return std::nullopt;
                }
            }
        }

        if (copy.isMember("poly_mesh")) {
            auto& mesh = copy["poly_mesh"];
            if (!mesh.isObject() || !mesh["positions"].isArray() || mesh["positions"].size() > 16384) {
                return std::nullopt;
            }

            for (unsigned int j = 0; j < mesh["positions"].size(); ++j) {
                auto& point = mesh["positions"][j];

                std::array<float, 3> vertex;
                if (!readVector(point, vertex)) {
                    return std::nullopt;
                }

                for (int i = 0; i != 3; ++i) {
                    point[i] = vertex[i] - pivot[i] + (i == 1 ? 24.0f : 0.0f);
                }
            }
        }

        geometry["bones"].append(std::move(copy));
    }

    if (completeBase) {
        completeBaseHead(geometry);
    }

    result["minecraft:geometry"].append(std::move(geometry));

    auto data = result.toStyledString();
    return data.size() <= MaxBytes ? std::optional(std::move(data)) : std::nullopt;
}

std::optional<Json::Value> ProfileGeometry::read(std::string_view data, bool completeBase) {
    if (data.empty() || data.size() > MaxBytes) {
        return std::nullopt;
    }

    Json::Value root;
    if (!Json::Reader().parse(std::string(data), root, false)) {
        return std::nullopt;
    }

    auto const* geometry = selectGeometry(root, GeometryIdentifier);
    if (!geometry) {
        return std::nullopt;
    }

    auto const& bones = (*geometry)["bones"];
    if (!bones.isArray() || bones.size() < 2 || bones.size() > MaxBones + 1) {
        return std::nullopt;
    }

    auto const& description = (*geometry)["description"];
    if (!description.isObject()) {
        return std::nullopt;
    }

    for (auto const* dimension : {"texture_width", "texture_height"}) {
        auto const& value = description[dimension];
        if (!value.isNumeric() || value.asInt(0) <= 0 || value.asInt(0) > 4096) {
            return std::nullopt;
        }
    }

    ll::SmallDenseSet<std::string>              names;
    ll::SmallDenseMap<std::string, std::string> parents;

    size_t cubes = 0;
    for (unsigned int i = 0; i < bones.size(); ++i) {
        auto const& bone = bones[i];
        if (!bone.isObject() || !bone["name"].isString()) {
            return std::nullopt;
        }

        auto name = bone["name"].asString("");
        if (name.empty() || name.size() > 128 || !names.insert(name).second) {
            return std::nullopt;
        }

        if (name != "head" && !bone["parent"].isString()) {
            return std::nullopt;
        }

        parents.emplace(name, bone["parent"].asString(""));
        for (auto const* field : {"pivot", "rotation", "scale", "bind_pose_rotation"}) {
            std::array<float, 3> point;
            if (bone.isMember(field) && !readVector(bone[field], point)) {
                return std::nullopt;
            }
        }

        if (bone.isMember("texture_meshes")) {
            return std::nullopt;
        }

        if (bone.isMember("cubes")) {
            if (!bone["cubes"].isArray()) {
                return std::nullopt;
            }

            cubes += bone["cubes"].size();
            if (cubes > 1024) {
                return std::nullopt;
            }

            for (unsigned int j = 0; j < bone["cubes"].size(); ++j) {
                auto const& cube = bone["cubes"][j];
                if (!cube.isObject()) {
                    return std::nullopt;
                }

                for (auto const* field : {"origin", "size", "rotation", "pivot"}) {
                    std::array<float, 3> point;
                    if (cube.isMember(field) && !readVector(cube[field], point)) {
                        return std::nullopt;
                    }
                }
            }
        }
    }

    if (!names.contains("head")) {
        return std::nullopt;
    }

    if (!parents["head"].empty()) {
        return std::nullopt;
    }

    for (auto const& name : names) {
        ll::SmallDenseSet<std::string> visited;

        auto ancestor = name;
        while (ancestor != "head") {
            auto found = parents.find(ancestor);
            if (found == parents.end() || !visited.insert(ancestor).second) {
                return std::nullopt;
            }
            ancestor = found->second;
        }
    }

    if (completeBase) {
        completeBaseHead(root["minecraft:geometry"][0]);
    }

    return root;
}

} // namespace companion
