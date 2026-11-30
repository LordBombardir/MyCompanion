#include "companion/component/behavior/Profile/ProfileWorldGeometry.h"

#include "companion/interop/GeometryHandle.h"
#include "companion/interop/PolygonQuad.h"

#include <mc/client/model/geom/Cube.h>
#include <mc/client/model/geom/ModelPart.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace companion {

bool prepareProfileWorldGeometry(ModelPart& part) {
    auto& mesh = part.mPolyMesh.get();
    if (mesh.mQuads->empty() && mesh.mTris->empty()) {
        return true;
    }

    std::vector<PolygonQuad> faces;

    auto append = [&](auto const& polygon) {
        PolygonQuad face;
        for (size_t i = 0; i < face.mVertices.size(); ++i) {
            auto const& vertex = polygon[std::min(i, polygon.size() - 1)];
            if (vertex.mPositionIndex >= mesh.mPositions->size() || vertex.mUVIndex >= mesh.mUVs->size()) {
                return false;
            }

            auto& target = face.mVertices[i];
            target       = {mesh.mPositions.get()[vertex.mPositionIndex], mesh.mUVs.get()[vertex.mUVIndex]};

            if (!mesh.mAreUVsNormalized) {
                if (part.mTexSize->x <= 0 || part.mTexSize->y <= 0) {
                    return false;
                }

                target.mUv.x /= part.mTexSize->x;
                target.mUv.y /= part.mTexSize->y;
            }

            if (!std::isfinite(target.mPosition.x) || !std::isfinite(target.mPosition.y)
                || !std::isfinite(target.mPosition.z) || !std::isfinite(target.mUv.x) || !std::isfinite(target.mUv.y)) {
                return false;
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

    // Keep the bone hierarchy and bind-pose coordinates. Only the representation
    // changes; native compileCubes consumes this owning polygon list unchanged.
    if (!addProfilePolygonCube(part)) return false;
    part.mCubes.get().back().mPolygons.get() = std::move(faces);

    mesh.mQuads->clear();
    mesh.mTris->clear();
    mesh.mPositions->clear();
    mesh.mUVs->clear();

    return true;
}

} // namespace companion
