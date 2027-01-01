#include "companion/interop/GeometryHandle.h"

#include "companion/interop/PolygonQuad.h"

#include <ll/api/memory/Signature.h>

#include <algorithm>
#include <cstddef>
#include <mc/client/model/Geometry.h>
#include <mc/client/model/GeometryGroup.h>
#include <mc/client/model/GeometryInfo.h>
#include <mc/client/model/geom/ModelPart.h>
#include <mc/client/model/models/SkeletonHeadModel.h>
#include <mc/deps/core/math/Matrix.h>

namespace companion {

using ll::memory_literals::operator""_sig;

template <class T, class Construct, class... Args>
static T* constructNative(Construct construct, Args&&... args) {
    if (!construct) return nullptr;

    auto* storage = static_cast<T*>(::operator new(sizeof(T)));
    try {
        construct(storage, std::forward<Args>(args)...);
    } catch (...) {
        ::operator delete(storage);
        throw;
    }
    return storage;
}

GeometryHandle::GeometryHandle(std::shared_ptr<GeometryInfo> info) : mInfo(std::move(info)) {}
GeometryHandle::GeometryHandle(GeometryHandle const&) = default;

GeometryHandle::~GeometryHandle() = default;

Geometry const* GeometryHandle::getGeometry() const { return mInfo ? mInfo->mPtr.get() : nullptr; }

std::unique_ptr<SkeletonHeadModel> createProfileSkeletonModel(GeometryHandle const& source) {
    // TODO: Request a safe GeometryPtr copy constructor in the SDK for SkeletonHeadModel::SkeletonHeadModel.
    using Construct             = void* (*)(SkeletonHeadModel*, GeometryHandle);
    static auto const construct = reinterpret_cast<Construct>(
        "55 56 57 48 81 EC B0 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 28 FE FF FF FF 48 89 55 E8 48 89 CE"_sig
            .resolve()
    );
    return std::unique_ptr<SkeletonHeadModel>(constructNative<SkeletonHeadModel>(construct, source));
}

std::shared_ptr<GeometryGroup> createProfileGeometryGroup() { return std::make_shared<GeometryGroup>(); }

ModelPartPtr createProfileModelPart() { return ModelPartPtr(new ModelPart(0, 0, 64, 64)); }

void ModelPartDeleter::operator()(ModelPart* part) const noexcept { delete part; }

bool loadProfileModelPart(ModelPart& part, GeometryHandle const& source, std::string_view name, ModelPart* parent) {
    auto const* geometry = source.getGeometry();
    auto const* node     = geometry ? geometry->getNode(name) : nullptr;
    if (!node) {
        return false;
    }

    // The resource-aware overload rejects a null ActorResourceDefinition.
    // Embedded profile geometry uses the independent overload, followed by
    // the same typed poly-mesh loader the resource-aware path would call.
    // TODO: Request a safe GeometryPtr copy constructor in the SDK for ModelPart::load.
    using Load             = bool (*)(ModelPart&, GeometryHandle, std::string_view, ModelPart*);
    static auto const load = reinterpret_cast<Load>(
        "55 41 57 41 56 56 57 53 48 81 EC 08 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 80 00 00 00 FE FF FF FF 4C 89 CF 4C 89 C3"_sig
            .resolve()
    );
    if (!load || !load(part, source, name, parent)) {
        return false;
    }

    if (!node->mMesh->mPositions->empty()) {
        part.loadPolyMesh(node->mPivot.get(), node->mBindPoseRotation.get(), node->mMesh.get());
    }

    return true;
}

bool translateProfileModelPart(ModelPart& part, glm::mat4x4& matrix) {
    // Matrix's ABI payload is a single GLM matrix. Use it directly for GUI geometry.
    static_assert(offsetof(Matrix, _m) == 0 && sizeof(Matrix) == sizeof(glm::mat4x4));
    static_assert(alignof(Matrix) == alignof(glm::mat4x4));
    part.translateTo(reinterpret_cast<Matrix&>(matrix), 1.0f);
    return true;
}

bool addProfilePolygonCube(ModelPart& part) {
    part.addBox(Vec3(0, 0, 0), Vec3(0, 0, 0), false, 0.0f, mce::Color::WHITE());
    return true;
}

void expandProfileModelBounds(ModelPart const& part, AABB& bounds) {
    // The old ModelPart::expandAABB iterated the raw polygon vertices of this part.
    for (auto const& cube : part.mCubes.get()) {
        for (auto const& face : cube.mPolygons.get()) {
            for (auto const& vertex : face.mVertices) {
                auto const& p = vertex.mPosition;
                bounds.min =
                    Vec3(std::min(bounds.min.x, p.x), std::min(bounds.min.y, p.y), std::min(bounds.min.z, p.z));
                bounds.max =
                    Vec3(std::max(bounds.max.x, p.x), std::max(bounds.max.y, p.y), std::max(bounds.max.z, p.z));
            }
        }
    }
}

} // namespace companion
