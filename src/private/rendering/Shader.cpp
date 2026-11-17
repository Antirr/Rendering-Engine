#include "../../public/rendering/Shader.h"

#include <fstream>
#include <sstream>
#include <glm/gtc/type_ptr.hpp>

#include "ecs/components/lighting/Light.h"

namespace
{
    std::string readFileToString(const std::string &filePath)
    {
        std::ifstream fileStream(filePath, std::ios::in);
        if (!fileStream.is_open())
        {
            printf("Could not open file: %s\n", filePath.c_str());
            return "";
        }
        std::stringstream buffer;
        buffer << fileStream.rdbuf();
        return buffer.str();
    }

    GLuint generateShader(const std::string &shaderPath, GLuint shaderType)
    {
        printf("Loading shader: %s\n", shaderPath.c_str());
        const std::string shaderText = readFileToString(shaderPath);
        const GLuint shader = glCreateShader(shaderType);
        const char *s_str = shaderText.c_str();
        glShaderSource(shader, 1, &s_str, nullptr);
        glCompileShader(shader);
        GLint success = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            char infoLog[512];
            glGetShaderInfoLog(shader, 512, NULL, infoLog);
            printf("Error! Shader issue [%s]: %s\n", shaderPath.c_str(), infoLog);
        }
        return shader;
    }
}

namespace Core
{
    Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath)
    {
        GLuint vertexShader = generateShader(vertexPath, GL_VERTEX_SHADER);
        GLuint fragmentShader = generateShader(fragmentPath, GL_FRAGMENT_SHADER);
        program = glCreateProgram();
        glAttachShader(program, vertexShader);
        glAttachShader(program, fragmentShader);
        glLinkProgram(program);

        int success;
        glGetProgramiv(program, GL_LINK_STATUS, &success);
        if (!success)
        {
            char infoLog[512];
            glGetProgramInfoLog(program, 512, NULL, infoLog);
            printf("Error! Linking shader [%s + %s]: %s\n", vertexPath.c_str(), fragmentPath.c_str(), infoLog);
        }

        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);

        locations.mvpMatrix = glGetUniformLocation(program, "mvpMatrix");
        locations.modelMatrix = glGetUniformLocation(program, "modelMatrix");
        locations.normalMatrix = glGetUniformLocation(program, "normalMatrix");
        locations.normalFlipY = glGetUniformLocation(program, "normalFlipY");
        locations.baseColor = glGetUniformLocation(program, "baseColor");
        locations.shininess = glGetUniformLocation(program, "shininess");
        locations.specularStrength = glGetUniformLocation(program, "specularStrength");

        glUseProgram(program);
        auto bindSampler = [this](const char* name, GLint slot)
        {
            const GLint location = glGetUniformLocation(program, name);
            if (location != -1) glUniform1i(location, slot);
        };
        bindSampler("albedoMap", AlbedoSlot);
        bindSampler("specularMap", SpecularSlot);
        bindSampler("normalMap", NormalSlot);

        GLuint blockIndex = glGetUniformBlockIndex(program, "LightBlock");

        if (blockIndex != GL_INVALID_INDEX)
            glUniformBlockBinding(program, blockIndex, ECS::LightBlockBinding);
    }

    Shader::~Shader()
    {
        if (program) glDeleteProgram(program);
    }

    Shader::Shader(Shader&& other) noexcept
        : program(std::exchange(other.program, 0)), locations(other.locations) {}

    Shader & Shader::operator=(Shader&& other) noexcept
    {
        if (this != &other)
        {
            if (program) glDeleteProgram(program);
            program = std::exchange(other.program, 0);
            locations = other.locations;
        }
        return *this;
    }

    void Shader::use() const
    {
        glUseProgram(program);
    }

    void Shader::setMvp(const Matrix4& mvp) const
    {
        glUniformMatrix4fv(locations.mvpMatrix, 1, GL_FALSE, glm::value_ptr(mvp));
    }

    void Shader::setModel(const Matrix4& model) const
    {
        if (locations.modelMatrix != -1) {
            glUniformMatrix4fv(locations.modelMatrix, 1, GL_FALSE, glm::value_ptr(model));
        }
        if (locations.normalMatrix != -1) {
            glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));
            glUniformMatrix3fv(locations.normalMatrix, 1, GL_FALSE, glm::value_ptr(normalMatrix));
        }
    }

    void Shader::setSurface(const Color &baseColor, float shininess, float specularStrength, bool flipNormalY) const
    {
        if (locations.baseColor != -1) glUniform4fv(locations.baseColor, 1, &baseColor.r);
        if (locations.shininess != -1) glUniform1f(locations.shininess, shininess);
        if (locations.specularStrength != -1) glUniform1f(locations.specularStrength, specularStrength);
        if (locations.normalFlipY != -1) glUniform1f(locations.normalFlipY, flipNormalY ? -1.f : 1.f);
    }
}
