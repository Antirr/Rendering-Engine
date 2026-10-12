#pragma once
#include "core/Math.h"

namespace Core::ECS
{
    struct EditorCamera
    {
        Vector2 viewInput = Vector2(0.0f, 0.0f);
        Vector2 positionInput = Vector2(0.0f, 0.0f);
        Vector2 lastViewInput = Vector2(0.0f, 0.0f);
        float y = 0.f;
        float moveSpeed = 5.f;
        float fastMoveSpeed = 12.f;
        float lookSpeed = 0.1f;
        float fovDelta = 0.f;
        bool rotate = false;
        bool moveFast = false;
    };
}
