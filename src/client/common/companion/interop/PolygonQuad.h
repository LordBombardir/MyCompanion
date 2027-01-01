#pragma once

#include <mc/deps/core/math/Vec2.h>
#include <mc/deps/core/math/Vec3.h>

#include <array>

// The SDK only forward-declares this type. Native Cube/ModelPart code stores
// four interleaved position/UV vertices (20 bytes each), without a vptr.
class PolygonQuad {
public:
    struct Vertex {
        Vec3 mPosition;
        Vec2 mUv;
    };

    std::array<Vertex, 4> mVertices;
};
