#pragma once

#include "core/Types.h"

namespace Core::ECS
{
    struct InspectorDrawer
    {
        enum InspectorType : uint8
        {
            Transform,
            Mesh,
            Sprite,
            Camera
        };

        InspectorType inspectorType = Transform;
        float value;
    };
}
