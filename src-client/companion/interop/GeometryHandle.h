#pragma once

#include <glm/mat4x4.hpp>
#include <memory>
#include <string_view>

class GeometryInfo;
class Geometry;
class GeometryGroup;

class AABB;
class ModelPart;

class SkeletonHeadModel;
namespace companion {

// GeometryPtr is empty in the SDK. The client uses a polymorphic handle:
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

struct ModelPartDeleter {
    void operator()(ModelPart* part) const noexcept;
};

using ModelPartPtr = std::unique_ptr<ModelPart, ModelPartDeleter>;

std::shared_ptr<GeometryGroup>     createProfileGeometryGroup();
std::unique_ptr<SkeletonHeadModel> createProfileSkeletonModel(GeometryHandle const& source);
ModelPartPtr                       createProfileModelPart();

bool loadProfileModelPart(ModelPart& part, GeometryHandle const& source, std::string_view name, ModelPart* parent);
bool translateProfileModelPart(ModelPart& part, glm::mat4x4& matrix);
bool addProfilePolygonCube(ModelPart& part);
void expandProfileModelBounds(ModelPart const& part, AABB& bounds);

} // namespace companion
