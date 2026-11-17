#pragma once

#include <memory>
#include <glad/glad.h>
#include <string>

namespace Core
{
    struct TextureSettings
    {
        GLint wrapS = GL_REPEAT;
        GLint wrapT = GL_REPEAT;
        GLint minFilter = GL_LINEAR_MIPMAP_LINEAR;
        GLint magFilter = GL_LINEAR;
        bool mipmaps = true;
    };

    class Texture
    {
        private:
            GLuint id = 0;

        public:
            Texture(const std::string& path, const TextureSettings& settings = {});
            Texture(int width, int height, const unsigned char* rgbaPixels);
            ~Texture();

            Texture(const Texture&) = delete;
            Texture& operator=(const Texture&) = delete;

            GLuint getId() const;

            static const std::shared_ptr<Texture>& empty();
            static const std::shared_ptr<Texture>& flatNormal();
    };
}
