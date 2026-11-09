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

    struct Color : glm::vec4
    {
        using glm::vec4::vec4;
        Color() : glm::vec4(1.f) {}
        Color(const glm::vec4& color) : glm::vec4(color) {}

        static const Color White;
        static const Color Black;
        static const Color Gray;
        static const Color LightGray;
        static const Color Red;
        static const Color Green;
        static const Color Blue;
        static const Color Cyan;
        static const Color Magenta;
        static const Color Yellow;
        static const Color Pink;
        static const Color Clear;
    };
    inline const Color Color::White { 1.f, 1.f, 1.f, 1.f };
    inline const Color Color::Black { 0.f, 0.f, 0.f, 1.f };
    inline const Color Color::Gray { 0.5f, 0.5f, 0.5f, 1.f };
    inline const Color Color::LightGray { 0.75f, 0.75f, 0.75f, 1.f };
    inline const Color Color::Red { 1.f, 0.f, 0.f, 1.f };
    inline const Color Color::Green { 0.f, 1.f, 0.f, 1.f };
    inline const Color Color::Blue { 0.f, 0.f, 1.f, 1.f };
    inline const Color Color::Cyan { 0.f, 1.f, 1.f, 1.f };
    inline const Color Color::Magenta { 1.f, 0.f, 1.f, 1.f };
    inline const Color Color::Yellow { 1.f, 0.92f, 0.016f, 1.f };
    inline const Color Color::Pink { 1.f, 0.41f, 0.71f, 1.f };
    inline const Color Color::Clear { 0.f, 0.f, 0.f, 0.f };

    static_assert(sizeof(Color) == sizeof(glm::vec4), "Color must stay exactly 4 floats");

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