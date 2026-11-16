#pragma once

namespace Core::ECS
{
    struct RenderTarget
    {
        bool enabled = false;
        int requestedWidth = 1;
        int requestedHeight = 1;

        unsigned int FBO = 0;
        unsigned int colorTexture = 0;
        unsigned int depthBuffer = 0;
        int width = 0;
        int height = 0;
    };
}