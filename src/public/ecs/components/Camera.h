#pragma once

#include "core/Math.h"

namespace Core::ECS
{
    struct Camera
    {
        float near = 0.1f;
        float far = 100.f;
        float fov = 60.f;

        float yaw = 0;
        float pitch = 0;

        Matrix4 viewMatrix {1.f};
        Matrix4 projectionMatrix {1.f};
    };
}
