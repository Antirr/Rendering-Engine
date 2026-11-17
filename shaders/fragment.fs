#version 400 core

const int LIGHT_TYPE_DIRECTIONAL = 0;
const int LIGHT_TYPE_POINT = 1;
const int LIGHT_TYPE_SPOT = 2;

struct Light {
    vec4 position; // xyz = position = w = type
    vec4 direction; //xyz = forward, w = range
    vec4 color; // xyz = rgb, w/a = intensity
    vec4 spot; // x = inner, y = outer angles
    vec4 attenuation; // x = constant, y = linear, z = quadratic
};

layout(std140) uniform LightBlock {
    Light lights[16];
    vec4 cameraPosition;
    vec4 ambient;
    ivec4 lightCount;
};

out vec4 FragColor;
uniform sampler2D albedoMap;
uniform sampler2D specularMap;
uniform sampler2D normalMap;
uniform vec4 baseColor;
uniform float shininess;
uniform float specularStrength;
uniform float normalFlipY;
in vec3 fPos;
in vec2 uv;
in mat3 fTBN;

void main()
{
    vec4 surfaceColor = baseColor * texture(albedoMap, uv);
    vec3 albedo = surfaceColor.rgb;

    vec3 tangentNormal = texture(normalMap, uv).rgb * 2.0 - 1.0; // [0,1] -> [-1, 1]
    tangentNormal.y *= normalFlipY;
    vec3 normal = normalize(fTBN * tangentNormal);
    if (!gl_FrontFacing) normal = -normal;

    float specularMask = texture(specularMap, uv).r;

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

            vec3 k = light.attenuation.xyz;
            attenuation = 1 / max(k.x + k.y * distance + k.z * distance * distance, 0.0001);

            float distanceRatio = distance / light.direction.w;
            float rangeFalloff = clamp(1.0 - pow(distanceRatio, 4.0), 0.0, 1.0);
            attenuation *= rangeFalloff * rangeFalloff;

            if (type == LIGHT_TYPE_SPOT)
            {
                vec3 spotForward = normalize(light.direction.xyz);
                float theta = dot(-lightDirection, spotForward);
                attenuation *= smoothstep(light.spot.y, light.spot.x, theta);
            }
        }

        float NDotL = dot(normal, lightDirection);
        float diffuse = max(NDotL, 0.0);
        float facesLight = step(0.0, NDotL); // no highlight on backside

        vec3 halfwayDirection = normalize(lightDirection + viewDirection);
        float specular = pow(max(dot(normal, halfwayDirection), 0.0), max(shininess, 1.0))
                        * facesLight * specularStrength * specularMask;

        vec3 radiance = light.color.rgb * light.color.a * attenuation;
        result += (albedo * diffuse + specular) * radiance;
    }
   FragColor = vec4(result, surfaceColor.a);
}