#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <algorithm>

#include "asset/AssimpLoader.h"
#include "public/rendering/Mesh.h"
#include "public/rendering/Texture.h"

//#define MAC_CLION
#define VSTUDIO

#ifdef MAC_CLION
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#endif

#ifdef VSTUDIO
// Note: install imgui with:
//     ./vcpkg.exe install imgui[glfw-binding,opengl3-binding]
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#endif

const glm::vec3 worldUp = glm::vec3(0.f, 1.f, 0.f);

int g_width = 800;
int g_height = 600;

float cameraMoveSpeed = 5.f;
float cameraRotationSpeed = 0.1f;
float cameraY = 0.f;
float cameraFov = 45.f;
float cameraFovDelta = 0.f;

glm::vec2 cameraPositionInput;
glm::vec2 cameraRotationInput;
glm::vec2 lastMousePosition;
bool isMouseDown = false;

void processInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    /** Camera Input */

    // forward, left, right, back local
    glm::vec2 moveInput = glm::vec2(0.f, 0.f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        moveInput.y += 1.f;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        moveInput.y -= 1.f;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        moveInput.x -= 1.f;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        moveInput.x += 1.f;

    if (glm::length(moveInput) > 0.f) moveInput = glm::normalize(moveInput);

    cameraPositionInput = moveInput;

    // up and down local
    cameraY = 0;
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        cameraY += 1.f;
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        cameraY -= 1.f;

    // change fov
    cameraFovDelta = 0.f;
    if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS)
        cameraFovDelta += 10.f;
    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS)
        cameraFovDelta -= 10.f;

    double mouseX;
    double mouseY;
    glfwGetCursorPos(window, &mouseX, &mouseY);
    glm::vec2 mouseInput = glm::vec2(mouseX, mouseY);

    cameraRotationInput = glm::vec2(0.f, 0.f);
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
    {
        if (isMouseDown)
            cameraRotationInput = mouseInput - lastMousePosition;

        isMouseDown = true;
    }
    else isMouseDown = false;

    lastMousePosition = mouseInput;

    /** ~End Camera Input */
}

void framebufferSizeCallback(GLFWwindow *window, int width, int height)
{
    g_width = width;
    g_height = height;
    glViewport(0, 0, width, height);
}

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

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow *window = glfwCreateWindow(g_width, g_height, "LearnOpenGL", NULL, NULL);
    if (window == NULL)
    {
        printf("Failed to create GLFW window\n");
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    if (!gladLoadGLLoader((GLADloadproc) glfwGetProcAddress))
    {
        printf("Failed to initialize GLAD\n");
        return -1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    //Setup platforms
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 400");

    glEnable(GL_DEPTH_TEST);
    glFrontFace(GL_CCW);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    const GLuint modelVertexShader = generateShader("shaders/modelVertex.vs", GL_VERTEX_SHADER);
    const GLuint fragmentShader = generateShader("shaders/fragment.fs", GL_FRAGMENT_SHADER);
    const GLuint textureShader = generateShader("shaders/texture.fs", GL_FRAGMENT_SHADER);

    int success;
    char infoLog[512];
    const unsigned int modelShaderProgram = glCreateProgram();
    glAttachShader(modelShaderProgram, modelVertexShader);
    glAttachShader(modelShaderProgram, fragmentShader);
    glLinkProgram(modelShaderProgram);
    glGetProgramiv(modelShaderProgram, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(modelShaderProgram, 512, NULL, infoLog);
        printf("Error! Making Shader Program: %s\n", infoLog);
    }
    const unsigned int textureShaderProgram = glCreateProgram();
    glAttachShader(textureShaderProgram, modelVertexShader);
    glAttachShader(textureShaderProgram, textureShader);
    glLinkProgram(textureShaderProgram);
    glGetProgramiv(textureShaderProgram, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(textureShaderProgram, 512, NULL, infoLog);
        printf("Error! Making Shader Program: %s\n", infoLog);
    }
    glDeleteShader(modelVertexShader);
    glDeleteShader(fragmentShader);
    glDeleteShader(textureShader);

    Core::Mesh quad = Core::Mesh::generateQuad();
    Core::Model quadModel({quad});
    quadModel.translate(glm::vec3(0,0,2.5));
    quadModel.scale(glm::vec3(5, 5, 1));

    Core::Model suzanne = Core::AssimpLoader::loadModel("assets/models/nonormalmonkey.obj");
    Core::Texture cmgtGatoTexture("assets/textures/CMGaTo_crop.png");

    //suzanne.rotate(glm::vec3(0.f, 1.f, 0.f), glm::radians(180.f));

    glm::vec4 clearColor = glm::vec4(0.2f, 0.2f, 0.2f, 1.0f);
    glClearColor(clearColor.r, clearColor.g, clearColor.b, clearColor.a);

    glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, -10.0f);
    glm::vec3 cameraTarget = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 cameraForward = glm::normalize(cameraTarget - cameraPos);
    glm::vec3 cameraRight = glm::normalize(glm::cross(worldUp, cameraForward));
    glm::vec3 cameraUp = glm::cross(cameraForward, cameraRight);

    //VP
    glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraForward, cameraUp);
    glm::mat4 projection = glm::perspective(glm::radians(45.0f), static_cast<float>(g_width) / static_cast<float>(g_height), 0.1f, 100.0f);

    GLint mvpMatrixUniform = glGetUniformLocation(modelShaderProgram, "mvpMatrix");
    GLint textureModelUniform = glGetUniformLocation(textureShaderProgram, "mvpMatrix");
    GLint textureUniform = glGetUniformLocation(textureShaderProgram, "text");

    double currentTime = glfwGetTime();
    double finishFrameTime = 0.0;
    float deltaTime = 0.0f;
    float rotationStrength = 100.0f;
    while (!glfwWindowShouldClose(window))
    {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        ImGui::Begin("Raw Engine v2");
        ImGui::Text("Hello :)");
        ImGui::End();

        processInput(window);

        // rotate camera
        if (isMouseDown)
        {
            float cameraYaw = glm::radians(cameraRotationInput.x * cameraRotationSpeed);
            float cameraPitch = glm::radians(cameraRotationInput.y * cameraRotationSpeed);
            cameraForward = glm::vec3(glm::rotate(glm::mat4(1.f), cameraYaw, worldUp) * glm::vec4(cameraForward, 0.f));
            glm::vec3 pitchedFront = glm::vec3(glm::rotate(glm::mat4(1.f), cameraPitch, cameraRight) * glm::vec4(cameraForward, 0.f));

            // don't flip
            if (std::abs(glm::dot(glm::normalize(pitchedFront), worldUp)) < 0.99f)
                cameraForward = pitchedFront;

            cameraForward = glm::normalize(cameraForward);
            cameraRight = glm::normalize(glm::cross(worldUp, cameraForward));
            cameraUp = glm::cross(cameraForward, cameraRight);
        }

        // Moving camera
        glm::vec3 moveDirection = cameraRight * cameraPositionInput.x + cameraForward * cameraPositionInput.y;
        cameraPos += moveDirection * cameraMoveSpeed * deltaTime;
        cameraPos += cameraUp * cameraY * cameraMoveSpeed * deltaTime;
        view = glm::lookAt(cameraPos, cameraPos + cameraForward, cameraUp);

        // change camera FOV
        cameraFov = std::clamp(cameraFov + (cameraFovDelta * deltaTime), 10.f, 120.f);
        projection = glm::perspective(glm::radians(cameraFov), static_cast<float>(g_width) / static_cast<float>(g_height), 0.1f, 100.0f);

        glUseProgram(textureShaderProgram);
        glUniformMatrix4fv(textureModelUniform, 1, GL_FALSE, glm::value_ptr(projection * view * quadModel.getModelMatrix()));
        glActiveTexture(GL_TEXTURE0);
        glUniform1i(textureUniform, 0);
        glBindTexture(GL_TEXTURE_2D, cmgtGatoTexture.getId());
        quadModel.render();
        glBindVertexArray(0);
        glActiveTexture(GL_TEXTURE0);

        glUseProgram(modelShaderProgram);
        glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, glm::value_ptr(projection * view * suzanne.getModelMatrix()));
        suzanne.render();
        glBindVertexArray(0);

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
        finishFrameTime = glfwGetTime();
        deltaTime = static_cast<float>(finishFrameTime - currentTime);
        currentTime = finishFrameTime;
    }
    glDeleteProgram(modelShaderProgram);
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwTerminate();
    return 0;
}