#include "companion/component/behavior/Profile/ProfileHeadPose.h"
#include "companion/interop/GeometryHandle.h"

#include <limits>

#include <mc/client/model/geom/ModelPart.h>

namespace companion {

ProfileHeadPose::ProfileHeadPose(ModelPart& part, float factor, std::optional<Vec3> geometryCenter)
: mPart(part),
  mPreviousScale(part.mScale.get()),
  mPreviousOffset(part.mOffset.get()) {
    // Cube::mOrigin/mSize stay zero in the native polygon constructor.
    // The visible bounds are in the polygon vertices.
    float const limit = std::numeric_limits<float>::max();

    AABB bounds(Vec3(limit, limit, limit), Vec3(-limit, -limit, -limit));
    expandProfileModelBounds(part, bounds);

    if (!geometryCenter
        && (bounds.min.x > bounds.max.x || bounds.min.y > bounds.max.y || bounds.min.z > bounds.max.z)) {
        return;
    }

    Vec3 const center = geometryCenter.value_or(Vec3(
        (bounds.min.x + bounds.max.x) * 0.5f,
        (bounds.min.y + bounds.max.y) * 0.5f,
        (bounds.min.z + bounds.max.z) * 0.5f
    ));

    part.mScale = Vec3(mPreviousScale.x * factor, mPreviousScale.y * factor, mPreviousScale.z * factor);
    // renderAtPosition applies mOffset after rotation, before scale. mPos is
    // the bone pivot and cannot compensate a change in the local vertex scale.
    part.mOffset = Vec3(
        mPreviousOffset.x + center.x * mPreviousScale.x * (1.0f - factor),
        mPreviousOffset.y + center.y * mPreviousScale.y * (1.0f - factor),
        mPreviousOffset.z + center.z * mPreviousScale.z * (1.0f - factor)
    );
}

ProfileHeadPose::~ProfileHeadPose() {
    mPart.mScale  = mPreviousScale;
    mPart.mOffset = mPreviousOffset;
}

} // namespace companion
