#pragma once

#include "glad/glad.h"
#include "core/Math.h"
#include "core/Types.h"

namespace Core::ECS
{
    enum class LightType : uint8 { Directional, Point, Spot };

    struct Light
    {
        LightType type = LightType::Point;
        Color color = Color::White;
        float intensity = 1.f;
        float range = 10.f;
        float innerAngle = 15.f;
        float outerAngle = 25.f;

        Light& operator=(const Light& otherLight) = default;
    };

    struct AmbientLight
    {
        Color color = Color::White;
        float intensity = 0.1f;
    };

    constexpr int MaxLights = 16;
    constexpr GLuint LightBlockBinding = 0;
}
