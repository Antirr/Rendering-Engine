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
            std::shared_ptr<Texture> albedoMap;
            std::shared_ptr<Texture> specularMap = Texture::empty();
            std::shared_ptr<Texture> normalMap = Texture::flatNormal();

        public:
            Material(std::shared_ptr<Shader> shader, const std::shared_ptr<Texture>& albedo = nullptr, Color baseColor = Color::White, float shininess = 32.f, float specularStrength = 0.5f)
                : shader(std::move(shader)), albedoMap(albedo ? std::move(albedo) : Texture::empty()), baseColor(baseColor), shininess(shininess), specularStrength(specularStrength)
            {}

            Color baseColor;
            float shininess = 32.f;
            float specularStrength = 0.5f;
            bool flipNormalY = false;

            void setAlbedoMap(const std::shared_ptr<Texture>& texture)
            {
                albedoMap = texture ? std::move(texture) : Texture::empty();
            }
            void setSpecularMap(const std::shared_ptr<Texture>& texture)
            {
                specularMap = texture ? std::move(texture) : Texture::empty();
            }
            void setNormalMap(const std::shared_ptr<Texture>& texture)
            {
                normalMap = texture ? std::move(texture) : Texture::flatNormal();
            }

            void bind(const Matrix4& viewProjection, const Matrix4& modelMatrix);
    };
}
