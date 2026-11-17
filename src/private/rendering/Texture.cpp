#include "rendering/Texture.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace Core
{
    Texture::Texture(const std::string &path, const TextureSettings& settings) {
        glGenTextures(1, &id);
        int width, height, nrComponents;
        unsigned char *data = stbi_load(path.c_str(), &width, &height, &nrComponents, 0);

        if (!data)
        {
            printf("Texture failed to load at path: %s\n", path.c_str());
            stbi_image_free(data);
            return;
        }

        GLenum format = 0;

        if (nrComponents == 1) format = GL_RED;
        else if (nrComponents == 2) format = GL_RG;
        else if (nrComponents == 3) format = GL_RGB;
        else if (nrComponents == 4)format = GL_RGBA;

        printf("Loaded with %d x %d [Components: %d]!\r\n", width, height, nrComponents);
        glBindTexture(GL_TEXTURE_2D, id);

        // stb packs rows tightly. OpenGL assumes 4-byte rows, skews RGB/greyscale images
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(format), width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

        if (nrComponents == 1) // Greyscale, red as grey
        {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_G, GL_RED);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_B, GL_RED);
        }

        GLint minFilter = settings.minFilter;
        if (settings.mipmaps) glGenerateMipmap(GL_TEXTURE_2D);
        else if (minFilter != GL_NEAREST && minFilter != GL_LINEAR) minFilter = GL_LINEAR;

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, settings.magFilter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, settings.wrapS);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, settings.wrapT);

        glBindTexture(GL_TEXTURE_2D, 0);
        stbi_image_free(data);
    }

    Texture::Texture(int width, int height, const unsigned char *rgbaPixels)
    {
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgbaPixels);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    Texture::~Texture()
    {
        if (id) glDeleteTextures(1, &id);
    }

    GLuint Texture::getId() const
    {
        return id;
    }

    const std::shared_ptr<Texture> & Texture::empty()
    {
        static const unsigned char pixel[4] = { 255, 255, 255, 255 };
        static auto texture = std::make_shared<Texture>(1, 1, pixel);
        return texture;
    }

    const std::shared_ptr<Texture> & Texture::flatNormal()
    {
        static const unsigned char pixel[4] = { 128, 128, 255, 255 };
        static auto texture = std::make_shared<Texture>(1, 1, pixel);
        return texture;
    }
}
