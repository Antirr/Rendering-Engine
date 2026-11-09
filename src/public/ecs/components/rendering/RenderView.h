#pragma once
#include "core/Math.h"

namespace Core::ECS
{
    struct RenderView
    {
        Matrix4 viewProjection;
        Vector3 cameraPosition;
    };
}
