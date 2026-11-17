#pragma once

#include "core/Math.h"

namespace Core
{
    struct Vertex
    {
        Vector3 position;
        Vector3 normal;
        Vector2 uv;
        Vector4 tangent;

        Vertex(Vector3 position, Vector3 normal, Vector2 uv, Vector4 tangent) : position(position), normal(normal), uv(uv), tangent(tangent) {}
    };
}
