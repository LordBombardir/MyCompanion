#include "companion/component/behavior/Profile/ProfileGuiGeometry.h"

#include "companion/interop/GeometryHandle.h"
#include "companion/interop/PolygonQuad.h"

#include <glm/gtc/matrix_transform.hpp>
#include <mc/client/model/models/SkeletonHeadModel.h>

#include <algorithm>
#include <unordered_map>

namespace companion {

namespace {

Vec3 transformPoint(glm::mat4x4 const& matrix, Vec3 const& point) {
    auto const result = matrix * glm::vec4(point.x, point.y, point.z, 1.0f);
    return Vec3(result.x, result.y, result.z);
}

float guiDepth(PolygonQuad const& face) {
    float depth = 0.0f;
    for (auto const& vertex : face.mVertices) {
        auto const& p = vertex.mPosition;
        // Z row of renderInGui's fixed isometric transform, before its
        // negative uniform scale. Larger values are farther from the viewer.
        depth += .556670368f * p.x + .5f * p.y + .663413942f * p.z;
    }

    return depth;
}

} // namespace

bool prepareProfileGuiGeometry(SkeletonHeadModel& model) {
    auto& root = model.mHead.get();

    std::unordered_map<ModelPart const*, glm::mat4x4> transforms;
    transforms.emplace(&root, glm::mat4x4(1.0f));

    std::vector<PolygonQuad> faces;
    for (auto* part : model.mAllParts.get()) {
        if (!part || part == &root) {
            continue;
        }

        auto const parent = transforms.find(part->mParent);
        if (parent == transforms.end()) {
            return false;
        }

        auto matrix = parent->second;
        if (!translateProfileModelPart(*part, matrix)) return false;

        auto const& offset = part->mOffset.get();
        auto const& scale  = part->mScale.get();

        matrix = glm::translate(matrix, glm::vec3(offset.x, offset.y, offset.z));
        matrix = glm::scale(matrix, glm::vec3(scale.x, scale.y, scale.z));

        transforms.emplace(part, matrix);
        if (part->mNeverRender || !part->mVisible) {
            continue;
        }

        for (auto const& cube : part->mCubes.get()) {
            for (auto face : cube.mPolygons.get()) {
                for (auto& vertex : face.mVertices) {
                    vertex.mPosition = transformPoint(matrix, vertex.mPosition);
                }

                faces.push_back(std::move(face));
            }
        }

        auto const& mesh = part->mPolyMesh.get();

        auto append = [&](auto const& polygon) {
            PolygonQuad face;
            for (size_t i = 0; i < 4; ++i) {
                auto const& v = polygon[std::min(i, polygon.size() - 1)];

                auto const position = v.mPositionIndex;
                auto const uv       = v.mUVIndex;

                if (position >= mesh.mPositions->size() || uv >= mesh.mUVs->size()) {
                    return false;
                }

                face.mVertices[i] = {transformPoint(matrix, mesh.mPositions.get()[position]), mesh.mUVs.get()[uv]};
                if (!mesh.mAreUVsNormalized) {
                    face.mVertices[i].mUv.x /= part->mTexSize->x;
                    face.mVertices[i].mUv.y /= part->mTexSize->y;
                }
            }

            faces.push_back(std::move(face));
            return true;
        };

        for (auto const& polygon : mesh.mQuads.get()) {
            if (!append(polygon)) {
                return false;
            }
        }
        for (auto const& polygon : mesh.mTris.get()) {
            if (!append(polygon)) {
                return false;
            }
        }
    }

    if (faces.empty()) {
        return false;
    }
    std::stable_sort(faces.begin(), faces.end(), [](auto const& a, auto const& b) {
        return guiDepth(a) > guiDepth(b);
    });

    // One cube is used as an owning native polygon list; UVs and vertex winding
    // come from the loader, so mirrored and per-face mappings remain intact.
    if (!addProfilePolygonCube(root)) return false;
    root.mCubes.get().back().mPolygons.get() = std::move(faces);
    root.mChildren->clear();

    model.mAllParts.get() = {&root};
    model.mAABB           = model.buildAABB();

    return true;
}

} // namespace companion
