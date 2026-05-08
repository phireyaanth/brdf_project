#version 410 core

// Data-driven BRDF rendering equation, evaluated against a MERL 3D texture.
//
// pixel_color = ambient + sum_k [ f_MERL(l_k, v) * L_k * max(0, n . l_k) ]
//
// where f_MERL is sampled from a 3D texture indexed by Rusinkiewicz
// half-difference coordinates (theta_h, theta_d, phi_d). Texture layout is
// (width, height, depth) = (phi_d=180, theta_d=90, theta_h=90); see
// MerlTexture.h for the coordinate convention.

in vec3 ourFragPos;
in vec3 ourNormal;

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

uniform sampler3D merlTexture;

const float kPi     = 3.14159265358979323846;
const float kHalfPi = 1.57079632679489661923;
const float kAmbientStrength = 0.15;


// Build an orthonormal frame around N. Pick a reference axis not parallel
// to N; the conditional avoids the singularity when N is colinear with z.
void buildTangentFrame(vec3 N, out vec3 T, out vec3 B)
{
    vec3 ref = (abs(N.z) < 0.9) ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
    T = normalize(cross(ref, N));
    B = normalize(cross(N, T));
}


// Evaluate f(l, v) by converting (l, v, n) to Rusinkiewicz coords and
// sampling the 3D texture. l, v, n must be unit vectors.
vec3 evaluateMERL(vec3 l, vec3 v, vec3 n)
{
    vec3 h = normalize(l + v);
    float thetaH = acos(clamp(dot(h, n), -1.0, 1.0));

    vec3 T, B;
    buildTangentFrame(h, T, B);

    // Project l into h's local frame.
    float lx = dot(l, T);
    float ly = dot(l, B);
    float lz = dot(l, h);

    float thetaD = acos(clamp(lz, -1.0, 1.0));
    float phiD   = atan(ly, lx);
    if (phiD < 0.0) phiD += kPi;            // reciprocity fold

    // MERL's nonuniform theta_h sampling: stored coord is sqrt(theta_h/(pi/2)).
    float thetaH_warped = sqrt(max(thetaH / kHalfPi, 0.0));

    vec3 uvw = vec3(
        clamp(phiD / kPi,            0.0, 1.0),   // -> phi_d (width axis)
        clamp(thetaD / kHalfPi,      0.0, 1.0),   // -> theta_d (height axis)
        clamp(thetaH_warped,         0.0, 1.0)    // -> theta_h (depth axis, warped)
    );

    return texture(merlTexture, uvw).rgb;
}


// Per-light contribution to the rendering equation.
vec3 lightContribution(vec3 l, vec3 v, vec3 n, vec3 lightCol, float intensity)
{
    float cosTheta = max(0.0, dot(n, l));
    if (cosTheta <= 0.0) return vec3(0.0);
    vec3 brdf = evaluateMERL(l, v, n);
    return brdf * lightCol * intensity * cosTheta;
}


void main()
{
    vec3 n = normalize(ourNormal);
    vec3 v = normalize(viewPos - ourFragPos);

    // ----- rendering equation -----
    vec3 color = kAmbientStrength * ambientColor;

    // Directional sun: stored direction is the direction the light travels;
    // negate to get the incoming direction at the surface.
    {
        vec3 l = normalize(-sunLight.direction);
        color += lightContribution(l, v, n, sunLight.color, sunLight.intensity);
    }

    // Point lights with quadratic attenuation.
    for (int k = 0; k < numPointLights; ++k)
    {
        vec3 toLight = pointLights[k].position - ourFragPos;
        float dist = length(toLight);
        vec3 l = toLight / dist;
        float atten = 1.0 / (1.0 + 0.05 * dist + 0.005 * dist * dist);
        color += lightContribution(l, v, n, pointLights[k].color,
                                   pointLights[k].intensity * atten);
    }

    // ----- exposure + tone map + gamma -----
    // Measured BRDFs have small diffuse f (~0.1) so the linear sum from a few
    // lights stays well below 1.0; multiply by an exposure factor before
    // clamping so mid-tones land in the visible range. Reinhard is skipped
    // for the same reason - it crushes mid-tones in this regime.
    const float kExposure = 2.5;
    color *= kExposure;
    color = clamp(color, 0.0, 1.0);
    color = pow(color, vec3(1.0 / 2.2));            // sRGB gamma

    fragColor = vec4(color, 1.0);
}
