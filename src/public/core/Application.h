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
            void initWorld();
    };
}
