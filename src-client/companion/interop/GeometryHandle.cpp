#include "companion/interop/GeometryHandle.h"

#include <ll/api/memory/Memory.h>

#include <mc/client/model/Geometry.h>
#include <mc/client/model/GeometryInfo.h>
#include <mc/client/model/geom/ModelPart.h>
#include <mc/client/model/models/SkeletonHeadModel.h>

namespace companion {

GeometryHandle::GeometryHandle(std::shared_ptr<GeometryInfo> info) : mInfo(std::move(info)) {}
GeometryHandle::GeometryHandle(GeometryHandle const&) = default;

GeometryHandle::~GeometryHandle() = default;

Geometry const* GeometryHandle::getGeometry() const { return mInfo ? mInfo->mPtr.get() : nullptr; }

std::unique_ptr<SkeletonHeadModel> createProfileSkeletonModel(GeometryHandle const& source) {
    // Use the exported constructor address with its recovered argument type.
    // Calling the SDK declaration with its empty GeometryPtr would pass one byte.
    using Construct = void* (*)(SkeletonHeadModel*, GeometryHandle);
    auto  construct = reinterpret_cast<Construct>(ll::memory::toFuncPtr(&SkeletonHeadModel::$ctor));
    auto* storage   = static_cast<SkeletonHeadModel*>(::operator new(sizeof(SkeletonHeadModel)));
    try {
        construct(storage, source);
    } catch (...) {
        ::operator delete(storage);
        throw;
    }

    return std::unique_ptr<SkeletonHeadModel>(storage);
}

bool loadProfileModelPart(ModelPart& part, GeometryHandle const& source, std::string_view name, ModelPart* parent) {
    auto const* geometry = source.getGeometry();

    auto const* node = geometry ? geometry->getNode(name) : nullptr;
    if (!node) {
        return false;
    }

    // The resource-aware overload rejects a null ActorResourceDefinition.
    // Embedded profile geometry uses the independent overload, followed by
    // the same typed poly-mesh loader the resource-aware path would call.
    using SdkLoad = bool (ModelPart::*)(GeometryPtr, std::string_view, ModelPart*);
    using Load    = bool (*)(ModelPart*, GeometryHandle, std::string_view, ModelPart*);
    auto load     = reinterpret_cast<Load>(ll::memory::toFuncPtr(static_cast<SdkLoad>(&ModelPart::load)));
    if (!load(&part, source, name, parent)) {
        return false;
    }

    if (!node->mMesh->mPositions->empty()) {
        part.loadPolyMesh(node->mPivot.get(), node->mBindPoseRotation.get(), node->mMesh.get());
    }

    return true;
}

} // namespace companion
