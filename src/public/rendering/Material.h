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
            Material(std::shared_ptr<Shader> shader, std::shared_ptr<Texture> texture = nullptr) : shader(std::move(shader)), texture(std::move(texture)) {}

            void bind(const Matrix4& modelViewProjection);
    };
}
