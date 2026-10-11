#include "core/Application.h"

int g_width = 800;
int g_height = 600;

int main()
{
    Core::Application app(g_width, g_height, "LearnOpenGL");
    app.run();

    return 0;
}