#include "rendering/Mesh.h"

#include "core/Math.h"

namespace Core
{
    Mesh::Mesh(std::vector<Vertex> vertices, std::vector<GLuint> indices) : vertices(vertices), indices(indices)
    {
        setupBuffers();
    }

    Mesh::~Mesh()
    {
        if (EBO) glDeleteBuffers(1, &EBO);
        if (VBO) glDeleteBuffers(1, &VBO);
        if (VAO) glDeleteVertexArrays(1, &VAO);
    }

    void Mesh::setupBuffers()
    {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizei>(sizeof(Vertex) * vertices.size()), &vertices[0], GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizei>(sizeof(unsigned int) * indices.size()), &indices[0], GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *) 0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *) offsetof(Vertex, normal));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *) offsetof(Vertex, uv));
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *) offsetof(Vertex, tangent));
        glBindVertexArray(0);
    }

    Mesh::Mesh(Mesh&& other) noexcept : vertices(std::move(other.vertices)), indices(std::move(other.indices)),
            VAO(std::exchange(other.VAO, 0)), VBO(std::exchange(other.VBO, 0)), EBO(std::exchange(other.EBO, 0))
    {
    }

    Mesh& Mesh::operator=(Mesh&& other) noexcept
    {
        if (this != &other)
        {
            if (EBO) glDeleteBuffers(1, &EBO);
            if (VBO) glDeleteBuffers(1, &VBO);
            if (VAO) glDeleteVertexArrays(1, &VAO);

            vertices = std::move(other.vertices);
            indices = std::move(other.indices);
            VAO = std::exchange(other.VAO, 0);
            VBO = std::exchange(other.VBO, 0);
            EBO = std::exchange(other.EBO, 0);
        }
        return *this;
    }

    Mesh Mesh::generateQuad()
    {
        const Vector3 normal = Vector3(0.0f, 0.0f, -1.0f);
        const Vector4 tangent = Vector4(1.0f, 0.0f, 0.0f, -1.0f);

        std::vector<Vertex> vertices;
        vertices.reserve(4);
        vertices.emplace_back(Vector3(-1.f, -1.f, 0.f), normal, Vector2(0.f, 1.f), tangent);
        vertices.emplace_back(Vector3(1.f, -1.f, 0.f), normal, Vector2(1.f, 1.f), tangent);
        vertices.emplace_back(Vector3(1.f, 1.f, 0.f), normal, Vector2(1.f, 0.f), tangent);
        vertices.emplace_back(Vector3(-1.f, 1.f, 0.f), normal, Vector2(0.f, 0.f), tangent);

        const std::vector<GLuint> indices = {0, 1, 2, 0, 2, 3};
        return Mesh(vertices, indices);
    }

    void Mesh::render()
    {
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, 0);
    }
}
