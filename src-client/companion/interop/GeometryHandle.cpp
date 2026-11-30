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

namespace {
using namespace ll::memory_literals;

template <class T, class Construct, class... Args>
T* constructNative(Construct construct, Args&&... args) {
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

using DestroyPart = void (*)(ModelPart*);

DestroyPart destroyPart() {
    // TODO: Request MCAPI for ModelPart::~ModelPart.
    static auto const destroy = reinterpret_cast<DestroyPart>(
        "41 56 56 57 53 48 83 EC 28 48 89 CE 48 8B 89 18 02 00 00 48 85 C9 74 ?? 48 8B 96 28 02 00 00"_sig.resolve()
    );
    return destroy;
}
} // namespace

GeometryHandle::GeometryHandle(std::shared_ptr<GeometryInfo> info) : mInfo(std::move(info)) {}
GeometryHandle::GeometryHandle(GeometryHandle const&) = default;

GeometryHandle::~GeometryHandle() = default;

Geometry const* GeometryHandle::getGeometry() const { return mInfo ? mInfo->mPtr.get() : nullptr; }

std::unique_ptr<SkeletonHeadModel> createProfileSkeletonModel(GeometryHandle const& source) {
    // TODO: Request MCAPI for the SkeletonHeadModel constructor and a complete GeometryPtr definition.
    using Construct = void* (*)(SkeletonHeadModel*, GeometryHandle);
    static auto const construct = reinterpret_cast<Construct>(
        "55 56 57 48 81 EC B0 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 28 FE FF FF FF 48 89 55 E8 48 89 CE"_sig
            .resolve()
    );
    return std::unique_ptr<SkeletonHeadModel>(constructNative<SkeletonHeadModel>(construct, source));
}

std::shared_ptr<GeometryGroup> createProfileGeometryGroup() {
    // TODO: Request MCAPI for the GeometryGroup constructor.
    using Construct             = void* (*)(GeometryGroup*);
    static auto const construct = reinterpret_cast<Construct>(
        "55 56 57 48 83 EC 50 48 8D 6C 24 50 48 C7 45 F8 FE FF FF FF 48 89 CF 0F 57 C0 0F 11 41 18"_sig.resolve()
    );
    if (auto* group = constructNative<GeometryGroup>(construct)) return std::shared_ptr<GeometryGroup>(group);
    return {};
}

ModelPartPtr createProfileModelPart() {
    // TODO: Request MCAPI for the ModelPart constructor.
    using Construct             = void* (*)(ModelPart*, int, int, int, int);
    static auto const construct = reinterpret_cast<Construct>(
        "55 41 57 41 56 41 54 56 57 53 48 83 EC 50 48 8D 6C 24 50 48 C7 45 F8 FE FF FF FF 49 89 CA"_sig.resolve()
    );
    if (!destroyPart()) return {};
    return ModelPartPtr(constructNative<ModelPart>(construct, 0, 0, 64, 64));
}

void ModelPartDeleter::operator()(ModelPart* part) const noexcept {
    destroyPart()(part);
    ::operator delete(part);
}

bool loadProfileModelPart(ModelPart& part, GeometryHandle const& source, std::string_view name, ModelPart* parent) {
    auto const* geometry = source.getGeometry();

    // TODO: Request MCAPI for Geometry::getNode, ModelPart::load and ModelPart::loadPolyMesh.
    using GetNode             = Geometry::Node const* (*)(Geometry const&, std::string_view);
    static auto const getNode = reinterpret_cast<GetNode>(
        "55 56 57 48 83 EC 70 48 8D 6C 24 70 48 C7 45 F8 FE FF FF FF 48 89 CE 48 81 C6 A0 00 00 00"_sig.resolve()
    );
    auto const* node = geometry && getNode ? getNode(*geometry, name) : nullptr;
    if (!node) {
        return false;
    }

    // The resource-aware overload rejects a null ActorResourceDefinition.
    // Embedded profile geometry uses the independent overload, followed by
    // the same typed poly-mesh loader the resource-aware path would call.
    using Load             = bool (*)(ModelPart&, GeometryHandle, std::string_view, ModelPart*);
    using LoadMesh         = void (*)(ModelPart&, Vec3 const&, Vec3 const&, Geometry::NodePolyMesh const&);
    static auto const load = reinterpret_cast<Load>(
        "55 41 57 41 56 56 57 53 48 81 EC 08 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 80 00 00 00 FE FF FF FF 4C 89 CF 4C 89 C3"_sig
            .resolve()
    );
    static auto const loadMesh = reinterpret_cast<LoadMesh>(
        "41 56 56 57 53 48 81 EC 78 01 00 00 44 0F 29 BC 24 60 01 00 00 44 0F 29 B4 24 50 01 00 00"_sig.resolve()
    );
    if (!load || !loadMesh || !load(part, source, name, parent)) {
        return false;
    }

    if (!node->mMesh->mPositions->empty()) {
        loadMesh(part, node->mPivot.get(), node->mBindPoseRotation.get(), node->mMesh.get());
    }

    return true;
}

bool translateProfileModelPart(ModelPart& part, glm::mat4x4& matrix) {
    // TODO: Request MCAPI for ModelPart::translateTo.
    // Matrix's ABI payload is a single GLM matrix. Use it directly for GUI geometry.
    static_assert(offsetof(Matrix, _m) == 0 && sizeof(Matrix) == sizeof(glm::mat4x4));
    static_assert(alignof(Matrix) == alignof(glm::mat4x4));
    using Translate             = void (*)(ModelPart&, glm::mat4x4&, float);
    static auto const translate = reinterpret_cast<Translate>(
        "56 57 53 48 81 EC 10 01 00 00 44 0F 29 9C 24 00 01 00 00 44 0F 29 94 24 F0 00 00 00 44 0F 29 8C 24 E0 00 00 00 44 0F 29 84 24 D0 00 00 00 0F 29 BC 24 C0 00 00 00 0F 29 B4 24 B0 00 00 00 48 8B 05 ?? ?? ?? ??"_sig
            .resolve()
    );
    if (!translate) return false;
    translate(part, matrix, 1.0f);
    return true;
}

bool addProfilePolygonCube(ModelPart& part) {
    // TODO: Request MCAPI for ModelPart::addBox.
    using AddBox          = void (*)(ModelPart&, Vec3 const&, Vec3 const&, bool, float, mce::Color const&);
    static auto const add = reinterpret_cast<AddBox>(
        "55 56 48 81 EC 38 01 00 00 48 8D AC 24 80 00 00 00 48 C7 85 B0 00 00 00 FE FF FF FF 48 89 CE F3 0F 10 9D F0 00 00 00"_sig
            .resolve()
    );
    if (!add) return false;
    add(part, Vec3(0, 0, 0), Vec3(0, 0, 0), false, 0.0f, mce::Color::WHITE());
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
