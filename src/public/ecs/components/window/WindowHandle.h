#pragma once

struct GLFWwindow;

namespace Core::ECS
{
    struct WindowHandle
    {
        GLFWwindow* handle = nullptr;
    };
}
