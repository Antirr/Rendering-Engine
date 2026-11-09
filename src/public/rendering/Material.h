#pragma once

#include <memory>
#include "Shader.h"
#include "Texture.h"
#include "Math.h"

namespace Core
{
    class Material
    {
        private:
            std::shared_ptr<Shader> shader;
            std::shared_ptr<Texture> texture;

        public:
            Material(std::shared_ptr<Shader> shader, std::shared_ptr<Texture> texture = nullptr, Color baseColor = Color::White, float shininess = 32.f)
                : shader(std::move(shader)), texture(texture ? texture : Texture::empty()), baseColor(baseColor), shininess(shininess) {}

            Color baseColor;
            float shininess = 32.f;

            void bind(const Matrix4& viewProjection, const Matrix4& modelMatrix);
    };
}
