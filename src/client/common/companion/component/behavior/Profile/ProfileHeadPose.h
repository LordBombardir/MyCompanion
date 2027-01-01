#pragma once

#include <mc/deps/core/math/Vec3.h>

#include <optional>

class ModelPart;
namespace companion {

// Scale a compiled head around its vertex bounds, preserving the bone pivot.

class ProfileHeadPose final {
    ModelPart& mPart;
    Vec3       mPreviousScale;
    Vec3       mPreviousOffset;

public:
    ProfileHeadPose(ModelPart& part, float factor, std::optional<Vec3> center = std::nullopt);

    ~ProfileHeadPose();

    ProfileHeadPose(ProfileHeadPose const&)            = delete;
    ProfileHeadPose& operator=(ProfileHeadPose const&) = delete;
};

} // namespace companion
