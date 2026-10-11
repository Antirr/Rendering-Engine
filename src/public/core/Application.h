#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Math.h"
#include "rendering/Model.h"

struct GLFWwindow;

namespace Core
{
    class Material;

    struct RenderObject
    {
        Model model;
        std::shared_ptr<Material> material;
    };

    class Application
    {
        private:
            GLFWwindow* window = nullptr;
            std::string title;
            int width;
            int height;

            Matrix4 cameraView;
            Matrix4 cameraProjection;
            Vector2 cameraPositionInput;
            Vector2 cameraRotationInput;
            Vector2 lastMousePosition;
            float cameraMoveSpeed = 5.f;
            float cameraRotationSpeed = 0.1f;
            float cameraY = 0.f;
            float cameraFov = 45.f;
            float cameraFovDelta = 0.f;
            bool isMouseDown = false;

            std::vector<RenderObject> models;

        public:
            Application(int width, int height, const std::string& title);
            ~Application();

            Application(const Application&) = delete;
            Application& operator=(const Application&) = delete;
            Application(Application&&) = delete;
            Application& operator=(Application&&) = delete;

            void run();

        private:
            void initWindow(const std::string& title, int width, int height);
            void initScene();
            void processInput(GLFWwindow* window);
            static void framebufferSizeCallback(GLFWwindow* window, int width, int height);
    };
}
