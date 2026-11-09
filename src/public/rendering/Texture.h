#pragma once

#include <memory>
#include <glad/glad.h>
#include <string>

namespace Core
{
    class Texture
    {
        private:
            GLuint id = 0;

        public:
            Texture(const std::string& path);
            Texture(int width, int height, const unsigned char* rgbaPixels);

            GLuint getId() const;

            static const std::shared_ptr<Texture>& empty();
    };
}
