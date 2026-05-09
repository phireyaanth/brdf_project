#include <cmath>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include "shape/TrefoilKnot.h"
#include "util/Shader.h"


namespace
{

// Curve r(t) = ((R + r*cos(qt)) cos(pt), (R + r*cos(qt)) sin(pt), r sin(qt))
glm::vec3 knotPosition(float t, float R, float r, int p, int q)
{
    float pt = static_cast<float>(p) * t;
    float qt = static_cast<float>(q) * t;
    float radial = R + r * std::cos(qt);
    return glm::vec3 {radial * std::cos(pt), radial * std::sin(pt), r * std::sin(qt)};
}

// Analytical derivative dr/dt for the tangent.
glm::vec3 knotTangent(float t, float R, float r, int p, int q)
{
    float pt = static_cast<float>(p) * t;
    float qt = static_cast<float>(q) * t;
    float radial = R + r * std::cos(qt);
    float dradial = -r * static_cast<float>(q) * std::sin(qt);
    float dx = dradial * std::cos(pt) - radial * static_cast<float>(p) * std::sin(pt);
    float dy = dradial * std::sin(pt) + radial * static_cast<float>(p) * std::cos(pt);
    float dz = r * static_cast<float>(q) * std::cos(qt);
    return glm::vec3 {dx, dy, dz};
}

}  // namespace


TrefoilKnot::TrefoilKnot(
        Shader * pShader,
        const glm::mat4 & model,
        float majorRadius,
        float minorRadius,
        int   pathSegments,
        int   tubeSegments,
        int   p,
        int   q
)
        : Mesh(pShader, model)
{
    const float kTwoPi = 2.0f * glm::pi<float>();

    // Pre-compute parallel-transported (T, N, B) frames along the knot curve.
    std::vector<glm::vec3> framesT(pathSegments);
    std::vector<glm::vec3> framesN(pathSegments);
    std::vector<glm::vec3> framesB(pathSegments);

    {
        // Initial frame at t=0.
        float t0 = 0.0f;
        glm::vec3 T0 = glm::normalize(knotTangent(t0, majorRadius, minorRadius, p, q));
        // Pick any vector not parallel to T0 as the seed for N0.
        glm::vec3 ref = (std::abs(T0.z) < 0.9f) ? glm::vec3 {0.0f, 0.0f, 1.0f}
                                                : glm::vec3 {1.0f, 0.0f, 0.0f};
        glm::vec3 N0 = glm::normalize(glm::cross(ref, T0));
        glm::vec3 B0 = glm::normalize(glm::cross(T0, N0));
        framesT[0] = T0;
        framesN[0] = N0;
        framesB[0] = B0;

        // Propagate via Rodrigues rotation: rotate previous N about (prev_T x cur_T).
        for (int i = 1; i < pathSegments; ++i)
        {
            float t = kTwoPi * static_cast<float>(i) / static_cast<float>(pathSegments);
            glm::vec3 T = glm::normalize(knotTangent(t, majorRadius, minorRadius, p, q));

            glm::vec3 axis = glm::cross(framesT[i - 1], T);
            float sinA = glm::length(axis);
            float cosA = glm::dot(framesT[i - 1], T);

            glm::vec3 N;
            if (sinA > 1e-6f)
            {
                axis /= sinA;
                glm::vec3 prevN = framesN[i - 1];
                N = prevN * cosA
                    + glm::cross(axis, prevN) * sinA
                    + axis * glm::dot(axis, prevN) * (1.0f - cosA);
                N = glm::normalize(N);
            }
            else
            {
                N = framesN[i - 1];
            }

            framesT[i] = T;
            framesN[i] = N;
            framesB[i] = glm::normalize(glm::cross(T, N));
        }
    }

    auto vertexAt = [&](int i, int j) {
        int idx = i % pathSegments;
        float t = kTwoPi * static_cast<float>(idx) / static_cast<float>(pathSegments);
        float v = kTwoPi * static_cast<float>(j) / static_cast<float>(tubeSegments);

        glm::vec3 center = knotPosition(t, majorRadius, minorRadius, p, q);
        glm::vec3 N = framesN[idx];
        glm::vec3 B = framesB[idx];

        float cv = std::cos(v), sv = std::sin(v);
        glm::vec3 outward = cv * N + sv * B;
        glm::vec3 pos    = center + minorRadius * outward;
        glm::vec3 normal = glm::normalize(outward);

        return Vertex {pos, normal, kColor};
    };

    for (int i = 0; i < pathSegments; ++i)
    {
        for (int j = 0; j < tubeSegments; ++j)
        {
            Vertex a = vertexAt(i,     j);
            Vertex b = vertexAt(i + 1, j);
            Vertex c = vertexAt(i + 1, j + 1);
            Vertex d = vertexAt(i,     j + 1);

            vertices.push_back(a);
            vertices.push_back(b);
            vertices.push_back(c);

            vertices.push_back(a);
            vertices.push_back(c);
            vertices.push_back(d);
        }
    }

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizei>(vertices.size() * sizeof(Vertex)),
                 vertices.data(),
                 GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}


void TrefoilKnot::render(float timeElapsedSinceLastFrame)
{
    pShader->use();
    pShader->setMat4("model", model);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}
