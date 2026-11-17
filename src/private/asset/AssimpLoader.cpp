#include "asset/AssimpLoader.h"

#include "../../public//rendering/Mesh.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

namespace Core
{
    Model AssimpLoader::loadModel(const std::string& path)
    {
        Assimp::Importer import;
        const aiScene *scene = import.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenNormals | aiProcess_CalcTangentSpace | aiProcess_MakeLeftHanded);

        if(!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
        {
            printf("Error: %s\n", import.GetErrorString());
            return Model({});
        }

        std::string directory = path.substr(0, path.find_last_of('/'));
        std::vector<Mesh> meshes;
        processNode(scene->mRootNode, scene, meshes);

        return Model(std::move(meshes));
    }

    void AssimpLoader::processNode(aiNode *node, const aiScene *scene, std::vector<Mesh>& meshes)
    {
        for(unsigned int i = 0; i < node->mNumMeshes; i++)
        {
            aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
            meshes.push_back(processMesh(mesh, scene));
        }

        for(unsigned int i = 0; i < node->mNumChildren; i++)
        {
            processNode(node->mChildren[i], scene, meshes);
        }
    }

    Mesh AssimpLoader::processMesh(aiMesh *mesh, const aiScene *scene)
    {
        std::vector<Vertex> vertices;
        std::vector<GLuint> indices;
        Vector2 uvs(0, 0);

        for(unsigned int i = 0; i < mesh->mNumVertices; i++)
        {
            if (mesh->mTextureCoords[0] != nullptr)
            {
                aiVector3D assimpUVs = mesh->mTextureCoords[0][i];
                uvs.x = assimpUVs.x;
                uvs.y = assimpUVs.y;
            }
            else
            {
                uvs.x = 0.0f;
                uvs.y = 0.0f;
            }
            const Vector3 position = Vector3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);
            const Vector3 normal = Vector3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z);

            Vector4 tangent;
            if (mesh->HasTangentsAndBitangents())
            {
                const Vector3 t = Vector3(mesh->mTangents[i].x, mesh->mTangents[i].y, mesh->mTangents[i].z);
                const Vector3 b = Vector3(mesh->mBitangents[i].x, mesh->mBitangents[i].y, mesh->mBitangents[i].z);
                const float handedness = glm::dot(glm::cross(normal, t), b) < 0.f ? -1.0f : 1.0f;
                tangent = Vector4(t, handedness);
            }
            else // assmip couldnt compute tangents
            {
                const Vector3 axis = std::abs(normal.x) < 0.9f ? Vector3(1.f, 0.f, 0.f) : Vector3(0.f, 1.f, 0.f);
                tangent = Vector4(glm::normalize(glm::cross(axis, normal)), 1.f);
            }
            vertices.emplace_back(position, normal, uvs, tangent);
        }
        aiFace face;
        for (unsigned int i = 0; i < mesh->mNumFaces; i++)
        {
            face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; j++)
            {
                indices.push_back(face.mIndices[j]);
            }
        }
        return Mesh(vertices, indices);
    }
}