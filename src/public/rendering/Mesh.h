#pragma once

#include <vector>
#include <glad/glad.h>
#include "Vertex.h"

namespace Core
{
    class Mesh
    {
        private:
            std::vector<Vertex> vertices;
            std::vector<GLuint> indices;
            GLuint VAO;
            GLuint VBO;
            GLuint EBO;

        public:
            Mesh(std::vector<Vertex> vertices, std::vector<GLuint> indices);
            void render();
            static Mesh generateQuad();

        private:
            void setupBuffers();
    };
}