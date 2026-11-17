#include "../../public/rendering/Material.h"

namespace Core
{
    static void bindTexture(GLint slot, const Texture& texture)
    {
        glActiveTexture(GL_TEXTURE0 + slot);
        glBindTexture(GL_TEXTURE_2D, texture.getId());
    }

    void Material::bind(const Matrix4& viewProjection, const Matrix4& modelMatrix)
    {
        shader->use();
        bindTexture(AlbedoSlot, *albedoMap);
        bindTexture(SpecularSlot, *specularMap);
        bindTexture(NormalSlot, *normalMap);
        glActiveTexture(GL_TEXTURE0);

        shader->setMvp(viewProjection * modelMatrix);
        shader->setModel(modelMatrix);
        shader->setSurface(baseColor, shininess, specularStrength, flipNormalY);
    }
}
