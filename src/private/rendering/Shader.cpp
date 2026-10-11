#include "../../public/rendering/Shader.h"

#include <fstream>
#include <sstream>
#include <glm/gtc/type_ptr.hpp>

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

        mvpLocation = glGetUniformLocation(program, "mvpMatrix");
        textureLocation = glGetUniformLocation(program, "text");

        glUseProgram(program);
        if (textureLocation != -1) glUniform1i(textureLocation, 0);
    }

    Shader::~Shader()
    {
        if (program) glDeleteProgram(program);
    }

    Shader::Shader(Shader&& other) noexcept : program(std::exchange(other.program, 0)), mvpLocation(other.mvpLocation), textureLocation(other.textureLocation)
    {
    }

    Shader & Shader::operator=(Shader&& other) noexcept
    {
        if (this != &other)
        {
            if (program) glDeleteProgram(program);
            program = std::exchange(other.program, 0);
            mvpLocation = other.mvpLocation;
            textureLocation = other.textureLocation;
        }
        return *this;
    }

    void Shader::use() const
    {
        glUseProgram(program);
    }

    void Shader::setMvp(const Matrix4& mvp) const
    {
        glUniformMatrix4fv(mvpLocation, 1, GL_FALSE, glm::value_ptr(mvp));
    }
}
