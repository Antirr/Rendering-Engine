#pragma once

#include <cmath>
#include <glm/glm.hpp>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/detail/type_quat.hpp>

namespace Core
{
    using Vector2 = glm::vec2;
    using Vector3 = glm::vec3;
    using Vector4 = glm::vec4;
    using Vector2Int = glm::ivec2;
    using Vector3Int = glm::ivec3;
    using Matrix3 = glm::mat3;
    using Matrix4 = glm::mat4;
    using Quaternion = glm::quat;
    using Color = glm::vec4;

    namespace Math
    {
        inline constexpr float PI = 3.14159265f;
        inline constexpr float DEG2RAD = PI / 180.f;
        inline constexpr float RAD2DEG = 180.f / PI;

        inline float Lerp(float a, float b, float time)
        {
            return a + (b - a) * time;
        }

        inline float Clamp(float value, float min, float max)
        {
            return glm::clamp(value, min, max);
        }

        inline Vector3 Normalize(Vector3 vector)
        {
            return glm::normalize(vector);
        }

        inline float Dot(Vector3 a, Vector3 b)
        {
            return glm::dot(Normalize(a), b);
        }

        inline float wrapAngle(float degrees)
        {
            degrees = std::fmod(degrees + 180.f, 360.f);
            if (degrees < 0.f) degrees += 360.f;
            return degrees - 180.f;
        }
    }
}