#pragma once
#include "core/Math.h"

namespace Core::ECS
{
    struct WorldTransform
    {
        Matrix4 matrix{1.f};

        Vector3 position() const { return Vector3(matrix[3]); }
        Vector3 right() const { return glm::normalize(Vector3(matrix[0])); }
        Vector3 up() const { return glm::normalize(Vector3(matrix[1])); }
        Vector3 forward() const { return glm::normalize(Vector3(matrix[2])); }
    };
}
