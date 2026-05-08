#version 410 core

in vec3 ourFragPos;
in vec3 ourNormal;
in vec3 ourColor;

out vec4 fragColor;

#define MAX_POINT_LIGHTS 4

struct PointLight
{
    vec3 position;
    vec3 color;
    float intensity;
};

struct DirectionalLight
{
    vec3 direction;
    vec3 color;
    float intensity;
};

uniform vec3 viewPos;
uniform vec3 ambientColor;
uniform DirectionalLight sunLight;
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform int numPointLights;

const float kShininess = 32.0;
const float kSpecularStrength = 0.5;

vec3 evalPhong(vec3 N, vec3 V, vec3 L, vec3 lightCol)
{
    float diff = max(dot(N, L), 0.0);
    vec3 R = reflect(-L, N);
    float spec = pow(max(dot(V, R), 0.0), kShininess);
    return (diff + kSpecularStrength * spec) * lightCol;
}

void main()
{
    vec3 N = normalize(ourNormal);
    vec3 V = normalize(viewPos - ourFragPos);

    vec3 lit = ambientColor;

    // Directional: stored direction is the direction the light travels;
    // flip to get the incoming direction at the surface.
    vec3 sunL = normalize(-sunLight.direction);
    lit += evalPhong(N, V, sunL, sunLight.color) * sunLight.intensity;

    for (int i = 0; i < numPointLights; ++i)
    {
        vec3 L = normalize(pointLights[i].position - ourFragPos);
        lit += evalPhong(N, V, L, pointLights[i].color) * pointLights[i].intensity;
    }

    fragColor = vec4(lit * ourColor, 1.0);
}
