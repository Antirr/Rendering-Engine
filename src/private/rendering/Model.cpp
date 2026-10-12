#include "rendering/Model.h"

namespace Core
{
    void Model::render()
    {
        for (int i = 0; i < meshes.size(); ++i)
        {
            meshes[i].render();
        }
    }

    Matrix4 Model::getModelMatrix() const
    {
        return this->modelMatrix;
    }
}