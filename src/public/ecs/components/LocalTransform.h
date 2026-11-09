#pragma once

#include "core/Math.h"

namespace Core::ECS
{
    const Vector3 WorldUp = Vector3(0.0f, 1.0f, 0.0f);
    const Vector3 WorldRight = Vector3(1.0f, 0.0f, 0.0f);
    const Vector3 WorldForward = Vector3(0.0f, 0.0f, 1.0f);

    struct LocalTransform
    {
        Vector3 position = Vector3(0.f, 0.f, 0.f);
        Quaternion rotation = Quaternion(1.f, 0.f, 0.f, 0.f);
        Vector3 scale = Vector3(1.f, 1.f, 1.f);

        Vector3 forward() const { return rotation * WorldForward; }
        Vector3 right() const { return rotation * WorldRight; }
        Vector3 up() const { return rotation * WorldUp; }
    };
}
