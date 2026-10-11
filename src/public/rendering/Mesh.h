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
            GLuint VAO = 0;
            GLuint VBO = 0;
            GLuint EBO = 0;

        public:
            Mesh(std::vector<Vertex> vertices, std::vector<GLuint> indices);
            ~Mesh();

            Mesh(const Mesh&) = delete;
            Mesh& operator=(const Mesh&) = delete;
            Mesh(Mesh&& other) noexcept;
            Mesh& operator=(Mesh&& other) noexcept;

            void render();
            static Mesh generateQuad();

        private:
            void setupBuffers();
    };
}