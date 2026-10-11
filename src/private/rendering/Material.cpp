#include "../../public/rendering/Material.h"

namespace Core
{
    void Material::bind(const Matrix4& modelViewProjection)
    {
        shader->use();
        if (texture) glBindTexture(GL_TEXTURE_2D, texture->getId());
        shader->setMvp(modelViewProjection);
    }
}
