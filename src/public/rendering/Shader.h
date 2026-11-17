#pragma once

#include <string>

#include "glad/glad.h"
#include "core/Math.h"
#include "core/Types.h"

namespace Core
{
    enum TextureSlot : GLint
    {
        AlbedoSlot = 0,
        SpecularSlot = 1,
        NormalSlot = 2
    };

    class Shader
    {
        private:
            struct UniformLocations
            {
                GLint mvpMatrix = -1;
                GLint modelMatrix = -1;
                GLint normalMatrix = -1;
                GLint normalFlipY = -1;
                GLint baseColor = -1;
                GLint shininess = -1;
                GLint specularStrength = -1;
            };

            GLuint program = 0;
            UniformLocations locations;

        public:
            Shader(const std::string& vertexPath, const std::string& fragmentPath);
            ~Shader();

            Shader(const Shader&) = delete;
            Shader& operator=(const Shader&) = delete;
            Shader(Shader&& other) noexcept;
            Shader& operator=(Shader&& other) noexcept;

            void use() const;
            void setMvp(const Matrix4& mvp) const;
            void setModel(const Matrix4& model) const;
            void setSurface(const Color& baseColor, float shininess, float specularStrength, bool flipNormalY) const;
    };
}
