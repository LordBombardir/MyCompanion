#include "companion/profile/ProfileHeadAppearance.h"

#include "companion/profile/ProfileGeometry.h"

#include <algorithm>
#include <cmath>

namespace companion {

namespace {

bool hasSurface(Json::Value const& bone) {
    return bone["cubes"].size() != 0 || bone["poly_mesh"]["positions"].size() != 0;
}

bool remapMesh(Json::Value& mesh, ProfileHeadLayerData const& layer, uint32_t width, uint32_t height, uint32_t top) {
    auto& uvs = mesh["uvs"];
    if (!uvs.isArray() || uvs.size() > 65536) {
        return false;
    }

    // Persona poly_mesh UVs use a bottom-left origin. Atlas pixels use top-left.
    // Bind UVs to frame zero's rectangle; playback replaces that rectangle's pixels.
    bool const normalized    = mesh["normalized_uvs"].asBool(false);
    auto const textureHeight = layer.mTextureHeight ? layer.mTextureHeight : layer.mImage.mHeight;
    for (unsigned int i = 0; i < uvs.size(); ++i) {
        auto& uv = uvs[i];
        if (!uv.isArray() || uv.size() != 2 || !uv[0].isNumeric() || !uv[1].isNumeric()) {
            return false;
        }

        float const x = static_cast<float>(uv[0].asDouble(0.0)) * (normalized ? layer.mImage.mWidth : 1.0f);
        float const y = textureHeight - static_cast<float>(uv[1].asDouble(0.0)) * (normalized ? textureHeight : 1.0f);
        if (!std::isfinite(x) || !std::isfinite(y) || x < -.01f || x > layer.mImage.mWidth + .01f || y < -.01f
            || y > layer.mImage.mHeight + .01f) {
            return false;
        }

        uv[0] = x / width;
        uv[1] = 1.0f - (top + y) / height;
    }

    mesh["normalized_uvs"] = true;
    return true;
}

bool remapCubes(Json::Value& cubes, uint32_t top) {
    for (unsigned int i = 0; i < cubes.size(); ++i) {
        auto& uv = cubes[i]["uv"];
        if (uv.isArray()) {
            if (uv.size() != 2 || !uv[0].isNumeric() || !uv[1].isNumeric()) {
                return false;
            }

            uv[1] = static_cast<float>(uv[1].asDouble(0.0)) + top;
        } else if (uv.isObject()) {
            for (auto const& face : uv.getMemberNames()) {
                auto& origin = uv[face]["uv"];
                if (!origin.isArray() || origin.size() != 2 || !origin[0].isNumeric() || !origin[1].isNumeric()) {
                    return false;
                }

                origin[1] = static_cast<float>(origin[1].asDouble(0.0)) + top;
            }
        } else {
            return false;
        }
    }
    return true;
}

} // namespace

std::optional<ProfileHeadAppearance> ProfileHeadAppearance::assemble(std::span<ProfileHeadLayerData const> layers) {
    if (layers.empty() || layers.size() > 4) {
        return std::nullopt;
    }

    struct Part {
        ProfileHeadLayerData const* mLayer;
        Json::Value                 mGeometry;
    };
    std::vector<Part> parts;

    uint32_t width     = 0;
    uint32_t height    = 0;
    size_t   boneCount = 1;

    for (auto const& layer : layers) {
        auto pack = ProfileGeometry::read(layer.mGeometry, false);
        if (!pack || !layer.mImage.isValid()) {
            return std::nullopt;
        }

        auto geometry = (*pack)["minecraft:geometry"][0];

        auto const& bones = geometry["bones"];

        bool visible = false;
        for (unsigned int i = 0; i < bones.size(); ++i) {
            visible = visible || hasSurface(bones[i]);
        }

        if (!visible) {
            continue;
        }

        // Cube box UVs are expressed in geometry pixels. Persona's layer images
        // use those same dimensions, including the full animation-strip height.
        auto const& description  = geometry["description"];
        auto const  sourceHeight = layer.mTextureHeight ? layer.mTextureHeight : layer.mImage.mHeight;
        if (description["texture_width"].asInt(0) != static_cast<int>(layer.mImage.mWidth)
            || description["texture_height"].asInt(0) != static_cast<int>(sourceHeight)
            || sourceHeight < layer.mImage.mHeight) {
            return std::nullopt;
        }

        width      = std::max(width, layer.mImage.mWidth);
        height    += layer.mImage.mHeight;
        boneCount += bones.size() - 1;

        if (height > 1024 || boneCount > ProfileGeometry::kMaxBones + 1) {
            return std::nullopt;
        }

        parts.push_back({&layer, std::move(geometry)});
    }

    if (parts.empty()) {
        return std::nullopt;
    }

    ProfileHeadAppearance result{
        {width, height, std::vector<uint8_t>(static_cast<size_t>(width) * height * 4)},
        {}
    };

    Json::Value geometry(Json::ValueType::ObjectValue);
    geometry["description"]["identifier"]     = "geometry.mycompanion.profile_head";
    geometry["description"]["texture_width"]  = static_cast<int>(width);
    geometry["description"]["texture_height"] = static_cast<int>(height);
    geometry["bones"].append(parts.front().mGeometry["bones"][0]);

    uint32_t top            = 0;
    size_t   animationBytes = 0;
    for (size_t index = 0; index < parts.size(); ++index) {
        auto& part = parts[index];

        auto const& layer = *part.mLayer;
        if (layer.mAnimation) {
            auto animation    = *layer.mAnimation;
            animation.mAtlasX = 0;
            animation.mAtlasY = top;
            if (animation.mWidth != layer.mImage.mWidth || animation.mHeight != layer.mImage.mHeight
                || static_cast<uint64_t>(animation.mHeight) * animation.mFrames != layer.mTextureHeight
                || !animation.isValid(result.mImage)) {
                return std::nullopt;
            }

            if (animationBytes + animation.mRgba.size() <= ProfileTextureAnimation::kMaxBytes) {
                animationBytes += animation.mRgba.size();
                result.mAnimations.push_back(std::move(animation));
            }
        }

        for (uint32_t row = 0; row < layer.mImage.mHeight; ++row) {
            auto const* source = layer.mImage.mRgba.data() + static_cast<size_t>(row) * layer.mImage.mWidth * 4;
            auto*       target = result.mImage.mRgba.data() + static_cast<size_t>(top + row) * width * 4;
            std::copy_n(source, static_cast<size_t>(layer.mImage.mWidth) * 4, target);
        }

        auto const prefix = "layer_" + std::to_string(index) + "_";

        auto& bones = part.mGeometry["bones"];
        for (unsigned int i = 1; i < bones.size(); ++i) {
            auto       bone   = bones[i];
            auto const parent = bone["parent"].asString("");

            bone["name"]   = prefix + bone["name"].asString("");
            bone["parent"] = parent == "head" ? "head" : prefix + parent;

            if ((bone.isMember("cubes") && !remapCubes(bone["cubes"], top))
                || (bone.isMember("poly_mesh") && !remapMesh(bone["poly_mesh"], layer, width, height, top))) {
                return std::nullopt;
            }

            geometry["bones"].append(std::move(bone));
        }

        top += layer.mImage.mHeight;
    }

    Json::Value pack(Json::ValueType::ObjectValue);
    pack["format_version"] = "1.12.0";
    pack["minecraft:geometry"].append(std::move(geometry));

    result.mGeometry = pack.toStyledString();
    if (!ProfileGeometry::read(result.mGeometry, false)) {
        return std::nullopt;
    }

    return result;
}

} // namespace companion
