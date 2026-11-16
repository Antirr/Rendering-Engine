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
#include "ecs/components/LocalTransform.h"
#include "../../public/ecs/components/window/WindowHandle.h"
#include "ecs/components/ActiveCamera.h"
#include "ecs/components/Camera.h"
#include "ecs/components/Scene.h"
#include "ecs/components/editor/EditorCamera.h"
#include "ecs/components/lighting/Light.h"
#include "ecs/components/rendering/MeshRenderer.h"
#include "ecs/components/rendering/SpriteRenderer.h"
#include "ecs/modules/EditorModule.h"
#include "ecs/modules/ImGuiModule.h"
#include "ecs/modules/LightingModule.h"
#include "ecs/modules/PhasesModule.h"
#include "ecs/modules/RenderModule.h"
#include "ecs/modules/TransformModule.h"
#include "ecs/modules/WindowModule.h"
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
    static void buildOpenGlScene(flecs::world& world, flecs::entity root)
    {
        auto modelShader = std::make_shared<Shader>("shaders/vertex.vs", "shaders/fragment.fs");
        auto textureShader = std::make_shared<Shader>("shaders/vertex.vs", "shaders/texture.fs");
        auto cmgtGatoTexture = std::make_shared<Texture>("assets/textures/CMGaTo_crop.png");
        auto gatoMaterial = std::make_shared<Material>(textureShader, cmgtGatoTexture);
        auto suzanneMaterial = std::make_shared<Material>(modelShader, nullptr, Color(0.8f, 0.3f, 0.2f, 1.f), 64.f);

        auto suzanneModel = std::make_shared<Model>(AssimpLoader::loadModel("assets/models/nonormalmonkey.obj"));

        auto quad = world.entity("Quad")
            .child_of(root)
            .set(ECS::LocalTransform{Vector3(0.f, 0.f, 2.5f), Quaternion(), Vector3(5.f, 5.f, 1.f)})
            .set(ECS::SpriteRenderer{gatoMaterial, true});

        auto suzanne = world.entity("Suzanne")
            .child_of(root)
            .add<ECS::LocalTransform>()
            .set(ECS::MeshRenderer{suzanneModel, suzanneMaterial});

        auto camera = world.entity("Camera")
            .set(ECS::LocalTransform{Vector3(0.f, 0.f, -10.f)})
            .set(ECS::Camera{})
            .add<ECS::ActiveCamera>();

        auto sun = world.entity("Sun")
            .child_of(root)
            .set(ECS::LocalTransform{ .rotation = Quaternion(glm::radians(Vector3(45.f, 30.f, 0.f))) })
            .set(ECS::Light{ .type = ECS::LightType::Directional });

        auto pointLight = world.entity("PointLight")
            .child_of(root)
            .set(ECS::LocalTransform{ .position = Vector3(2.f, 2.f, -3.f) })
            .set(ECS::Light{ .type = ECS::LightType::Point, .intensity = 15.f });
    }

    Application* Application::instance = nullptr;

    Application::Application(int width, int height, const std::string &title)
    {
        instance = this;
        initWindow(title, width, height);
        initWorld();
    }

    Application::~Application()
    {
        // Destroy entities and assets first: their destructors call glDelete*
        world.reset();
        glfwDestroyWindow(window);
        glfwTerminate();
        if (instance == this) instance = nullptr;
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

        if (!gladLoadGLLoader((GLADloadproc) glfwGetProcAddress))
        {
            printf("Failed to initialize GLAD\n");
            return;
        }
    }

    void Application::initWorld()
    {
        world = std::make_unique<flecs::world>();
        world->set<ECS::WindowHandle>({window});

        world->import<ECS::PhasesModule>();
        world->import<ECS::WindowModule>();
        //world->import<ECS::InputModule>();
        world->import<ECS::ImGuiModule>();
        world->import<ECS::TransformModule>();
        //world->import<ECS::CameraModule>();
        world->import<ECS::RenderModule>();
        world->import<ECS::LightingModule>();
        world->import<ECS::EditorModule>();

        auto sceneRoot = world->entity("Scene")
            .set(ECS::Scene{"OpenGlTest"});

        buildOpenGlScene(*world, sceneRoot);
    }

    void Application::run()
    {
        double currentTime = glfwGetTime();
        double finishFrameTime = 0.0;
        float deltaTime = 0.0f;
        while (!glfwWindowShouldClose(window))
        {
            finishFrameTime = glfwGetTime();
            deltaTime = static_cast<float>(finishFrameTime - currentTime);
            currentTime = finishFrameTime;

            glfwPollEvents();
            world->progress(deltaTime);
            glfwSwapBuffers(window);
        }
    }
}
