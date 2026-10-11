#pragma once

#include <string>

#include "glad/glad.h"
#include "core/Math.h"

namespace Core
{
    class Shader
    {
        private:
            GLuint program = 0;
            GLint mvpLocation = -1;
            GLint textureLocation = -1;

        public:
            Shader(const std::string& vertexPath, const std::string& fragmentPath);
            ~Shader();

            Shader(const Shader&) = delete;
            Shader& operator=(const Shader&) = delete;
            Shader(Shader&& other) noexcept;
            Shader& operator=(Shader&& other) noexcept;

            void use() const;
            void setMvp(const Matrix4& mvp) const;
    };
}
