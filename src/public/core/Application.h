#pragma once

#include <memory>
#include <string>
#include <flecs.h>

struct GLFWwindow;

namespace Core
{
    class Material;

    class Application
    {
        private:
            GLFWwindow* window = nullptr;
            std::unique_ptr<flecs::world> world;
            flecs::entity sceneRoot;
            static Application* instance;

        public:
            Application(int width, int height, const std::string& title);
            ~Application();

            Application(const Application&) = delete;
            Application& operator=(const Application&) = delete;
            Application(Application&&) = delete;
            Application& operator=(Application&&) = delete;

            static Application& Instance() { return *instance; }

            void loadScene(int index);

            void run();

        private:
            void initWindow(const std::string& title, int width, int height);
            void initWorld();
    };
}
