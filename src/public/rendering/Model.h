#pragma once

#include <utility>
#include <vector>
#include "Mesh.h"
#include "core/Math.h"

namespace Core
{
    class Model
    {
        private:
            std::vector<Mesh> meshes;
            Matrix4 modelMatrix;

        public:
            Model(std::vector<Mesh> meshes) : meshes(std::move(meshes)), modelMatrix(1) {}
            Model(Mesh mesh) : modelMatrix(1)
            {
                meshes.push_back(std::move(mesh));
            }

            void render();

            Matrix4 getModelMatrix() const;
    };
}
