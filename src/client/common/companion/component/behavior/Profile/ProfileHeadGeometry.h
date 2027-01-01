#pragma once

#include "companion/interop/GeometryHandle.h"
#include "companion/profile/ProfileResolver.h"

#include <mc/deps/core/math/Vec3.h>

#include <memory>
#include <vector>

class GeometryGroup;

class ModelPart;

class SkeletonHeadModel;
namespace companion {

class ProfileHeadGeometry final {
public:
    std::shared_ptr<GeometryGroup>          mGroup;
    std::vector<ModelPartPtr>               mChildren;
    std::unique_ptr<SkeletonHeadModel>      mModel;
    Vec3                                    mCenter{0.0f, -4.0f, 0.0f};
    bool                                    mBorrowed = false;

    ProfileHeadGeometry();

    ~ProfileHeadGeometry();
};

std::shared_ptr<ProfileHeadGeometry> getProfileHeadGeometry(ResolvedProfileTexture const& skin, bool gui = false);

void clearProfileHeadGeometries();
} // namespace companion
