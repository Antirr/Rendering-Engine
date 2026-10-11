#include "rendering/Model.h"

#include <glm/gtc/matrix_transform.hpp>

namespace Core
{
    void Model::render()
    {
        for (int i = 0; i < meshes.size(); ++i)
        {
            meshes[i].render();
        }
    }

    void Model::translate(Vector3 translation)
    {
        modelMatrix = glm::translate(modelMatrix, translation);
    }

    void Model::rotate(Vector3 axis, float radians)
    {
        modelMatrix = glm::rotate(modelMatrix, radians, axis);
    }

    void Model::scale(Vector3 scale)
    {
        modelMatrix = glm::scale(modelMatrix, scale);
    }

    Matrix4 Model::getModelMatrix() const
    {
        return this->modelMatrix;
    }
}