#version 400 core
out vec4 FragColor;
in vec3 fNor;
in vec2 uv;
uniform sampler2D fTexture;

void main()
{
    vec4 diffuse = texture(fTexture, uv);
    FragColor = vec4(diffuse.r, diffuse.g, diffuse.b, 1);
}