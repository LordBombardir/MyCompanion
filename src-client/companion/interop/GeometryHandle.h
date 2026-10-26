#pragma once

#include <memory>
#include <string_view>

class GeometryInfo;
class Geometry;

class ModelPart;

class SkeletonHeadModel;
namespace companion {

// GeometryPtr is empty in the SDK. Native 26.51.1 uses a polymorphic handle:
// vptr, shared_ptr<GeometryInfo>. SkeletonHeadModel's ctor and ModelPart::load
// copy the owner at +8/+16 and destroy their by-value handle before returning.
class GeometryHandle {
    std::shared_ptr<GeometryInfo> mInfo;

public:
    explicit GeometryHandle(std::shared_ptr<GeometryInfo> info);
    GeometryHandle(GeometryHandle const&);

    Geometry const* getGeometry() const;

    // Keep the vptr required by the native by-value GeometryPtr ABI.
    virtual ~GeometryHandle();
};

std::unique_ptr<SkeletonHeadModel> createProfileSkeletonModel(GeometryHandle const& source);

bool loadProfileModelPart(ModelPart& part, GeometryHandle const& source, std::string_view name, ModelPart* parent);

} // namespace companion
