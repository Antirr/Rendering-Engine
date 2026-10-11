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

            void translate(Vector3 translation);
            void rotate(Vector3 axis, float radians);
            void scale(Vector3 scale);
            Matrix4 getModelMatrix() const;
    };
}
