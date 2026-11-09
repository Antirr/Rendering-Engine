#version 400 core

const int LIGHT_TYPE_DIRECTIONAL = 0;
const int LIGHT_TYPE_POINT = 1;
const int LIGHT_TYPE_SPOT = 2;

struct Light {
    vec4 position; // xyz = position = w = type
    vec4 direction; //xyz = forward, w = range
    vec4 color; // xyz = rgb, w/a = intensity
    vec4 spot; // x = inner, y = outer angles
};

layout(std140) uniform LightBlock {
    Light lights[16];
    vec4 cameraPosition;
    vec4 ambient;
    ivec4 lightCount;
};

out vec4 FragColor;
uniform sampler2D fTexture;
uniform vec4 baseColor;
uniform float shininess;
uniform bool hasTexture;
in vec3 fPos;
in vec3 fNor;
in vec2 uv;

void main()
{
    vec4 surfaceColor = baseColor;
    if (hasTexture) surfaceColor *= texture(fTexture, uv);

    vec3 albedo = surfaceColor.rgb;
    vec3 normal = normalize(fNor);
    vec3 viewDirection = normalize(cameraPosition.xyz - fPos);
    vec3 result = albedo * ambient.rgb;

    for (int i = 0; i < lightCount.x; i++)
    {
        Light light = lights[i];
        int type = int(light.position.w);
        vec3 lightDirection;
        float attenuation = 1.0;

        if (type == LIGHT_TYPE_DIRECTIONAL) lightDirection = normalize(-light.direction.xyz);
        else
        {
            vec3 toLight = light.position.xyz - fPos;
            float distance = length(toLight);
            lightDirection = toLight / distance;
            float range = light.direction.w;
            float distanceRatio = distance / range;
            float rangeFalloff = clamp(1.0 - pow(distanceRatio, 4.0), 0.0, 1.0);
            attenuation = (rangeFalloff * rangeFalloff) / (distance * distance + 1);

            if (type == LIGHT_TYPE_SPOT)
            {
                vec3 spotForward = normalize(light.position.xyz);
                float theta = dot(-lightDirection, spotForward);
                attenuation *= smoothstep(light.spot.y, light.spot.x, theta);
            }
        }

        float diffuse = max(dot(normal, lightDirection), 0.0);
        vec3 halfwayDirection = normalize(lightDirection + viewDirection);
        float facesLight = step(0.0, dot(normal, lightDirection)); // no highlight on backside
        float specular = pow(max(dot(normal, halfwayDirection), 0.0), 32.0) * step(0.0, dot(normal, lightDirection));

        vec3 radiance = light.color.rgb * light.color.a * attenuation;
        result += (albedo * diffuse + specular) * radiance;
    }
   FragColor = vec4(result, surfaceColor.a);
}