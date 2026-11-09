#include "../../public/rendering/Material.h"

namespace Core
{
    void Material::bind(const Matrix4& viewProjection, const Matrix4& modelMatrix)
    {
        shader->use();
        if (texture) glBindTexture(GL_TEXTURE_2D, texture->getId());
        shader->setMvp(viewProjection * modelMatrix);
        shader->setModel(modelMatrix);
        shader->setSurface(baseColor, shininess, texture != nullptr);
    }
}
