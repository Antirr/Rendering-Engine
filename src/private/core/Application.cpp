#include "core/Application.h"

#include <glad/glad.h>
#include <glfw/glfw3.h>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>

#include "asset/AssimpLoader.h"
#include "rendering/Material.h"
#include "rendering/Mesh.h"
#include "rendering/Model.h"
#include "rendering/Texture.h"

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

namespace Core
{
    const Vector3 worldUp = Vector3(0.f, 1.f, 0.f);

    static void initRenderState()
    {
        glEnable(GL_DEPTH_TEST);
        glFrontFace(GL_CCW);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    }

    Application::Application(int width, int height, const std::string &title) : width(width), height(height), title(title)
    {
        initWindow(title, width, height);
        initRenderState();
        initScene();
    }

    Application::~Application()
    {
        models.clear();

        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();

        glfwDestroyWindow(window);
        glfwTerminate();
    }

    void Application::processInput(GLFWwindow* window)
    {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        /** Camera Input */

        // forward, left, right, back local
        Vector2 moveInput = Vector2(0.f, 0.f);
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
        Vector2 mouseInput = Vector2(mouseX, mouseY);

        cameraRotationInput = Vector2(0.f, 0.f);
        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
        {
            if (isMouseDown) cameraRotationInput = mouseInput - lastMousePosition;
            isMouseDown = true;
        }
        else isMouseDown = false;

        lastMousePosition = mouseInput;

        /** ~End Camera Input */
    }

    void Application::framebufferSizeCallback(GLFWwindow *window, int width, int height)
    {
        Application* application = static_cast<Application*>(glfwGetWindowUserPointer(window));
        application->width = width;
        application->height = height;
        glViewport(0, 0, width, height);
    }

    void Application::initWindow(const std::string& title, int width, int height)
    {
        glfwInit();
        glfwWindowHint(GLFW_SAMPLES, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

        window = glfwCreateWindow(width, height, title.c_str(), NULL, NULL);
        if (window == NULL)
        {
            printf("Failed to create GLFW window\n");
            glfwTerminate();
            return;
        }
        glfwMakeContextCurrent(window);

        glfwSetWindowUserPointer(window, this);
        glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

        if (!gladLoadGLLoader((GLADloadproc) glfwGetProcAddress))
        {
            printf("Failed to initialize GLAD\n");
            return;
        }

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO &io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

        //Setup platforms
        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init("#version 400");
    }

    void Application::run()
    {
        Vector3 cameraPos = Vector3(0.0f, 0.0f, -10.0f);
        Vector3 cameraTarget = Vector3(0.0f, 0.0f, 0.0f);
        Vector3 cameraForward = glm::normalize(cameraTarget - cameraPos);
        Vector3 cameraRight = glm::normalize(glm::cross(worldUp, cameraForward));
        Vector3 cameraUp = glm::cross(cameraForward, cameraRight);

        double currentTime = glfwGetTime();
        double finishFrameTime = 0.0;
        float deltaTime = 0.0f;
        while (!glfwWindowShouldClose(window))
        {
            // if minimize stop and wait until window is restored
            if (width == 0 || height == 0)
            {
                glfwWaitEvents();
                currentTime = glfwGetTime();
                continue;
            }

            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            // IMGUI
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
                cameraForward = Vector3(glm::rotate(glm::mat4(1.f), cameraYaw, worldUp) * glm::vec4(cameraForward, 0.f));
                Vector3 pitchedFront = Vector3(glm::rotate(glm::mat4(1.f), cameraPitch, cameraRight) * glm::vec4(cameraForward, 0.f));

                // don't flip
                if (std::abs(glm::dot(glm::normalize(pitchedFront), worldUp)) < 0.99f)
                    cameraForward = pitchedFront;

                cameraForward = glm::normalize(cameraForward);
                cameraRight = glm::normalize(glm::cross(worldUp, cameraForward));
                cameraUp = glm::cross(cameraForward, cameraRight);
            }

            // Moving camera
            Vector3 moveDirection = cameraRight * cameraPositionInput.x + cameraForward * cameraPositionInput.y;
            cameraPos += moveDirection * cameraMoveSpeed * deltaTime;
            cameraPos += cameraUp * cameraY * cameraMoveSpeed * deltaTime;
            cameraView = glm::lookAt(cameraPos, cameraPos + cameraForward, cameraUp);

            // change camera FOV
            cameraFov = std::clamp(cameraFov + (cameraFovDelta * deltaTime), 10.f, 120.f);
            cameraProjection = glm::perspective(glm::radians(cameraFov), static_cast<float>(width) / static_cast<float>(height), 0.1f, 100.0f);

            const Matrix4 viewProjection = cameraProjection * cameraView;
            for (auto& renderable : models)
            {
                renderable.material->bind(viewProjection * renderable.model.getModelMatrix());
                renderable.model.render();
            }
            glBindVertexArray(0);

            // IMGUI
            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            glfwSwapBuffers(window);
            glfwPollEvents();
            finishFrameTime = glfwGetTime();
            deltaTime = static_cast<float>(finishFrameTime - currentTime);
            currentTime = finishFrameTime;
        }
    }

    void Application::initScene()
    {
        auto modelShader = std::make_shared<Shader>("shaders/modelVertex.vs", "shaders/fragment.fs");
        auto textureShader = std::make_shared<Shader>("shaders/modelVertex.vs", "shaders/texture.fs");
        auto cmgtGatoTexture = std::make_shared<Texture>("assets/textures/CMGaTo_crop.png");

        auto suzanneMaterial = std::make_shared<Material>(modelShader);
        auto quadMaterial = std::make_shared<Material>(textureShader, cmgtGatoTexture);

        Model quadModel(Mesh::generateQuad());
        quadModel.translate(Vector3(0,0,2.5));
        quadModel.scale(Vector3(5, 5, 1));

        Model suzanne = AssimpLoader::loadModel("assets/models/nonormalmonkey.obj");

        models.push_back(RenderObject{std::move(quadModel), quadMaterial});
        models.push_back(RenderObject{std::move(suzanne), suzanneMaterial});
    }
}
