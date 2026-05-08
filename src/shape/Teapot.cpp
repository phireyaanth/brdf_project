#include <cmath>

#include <glm/glm.hpp>

#include "shape/Teapot.h"
#include "util/Shader.h"


namespace
{

// Newell's teapot Bezier patch data (public domain). Generated from the
// canonical 32-patch / 306-control-point definition; 0-based indices.
#include "teapot_data.inc"


inline glm::vec3 controlPoint(int idx)
{
    return glm::vec3 {kControlPoints[idx][0], kControlPoints[idx][1], kControlPoints[idx][2]};
}


// Cubic Bernstein basis B_i(t) for i in {0,1,2,3}.
inline float bernstein(int i, float t)
{
    float omt = 1.0f - t;
    switch (i)
    {
    case 0: return omt * omt * omt;
    case 1: return 3.0f * t * omt * omt;
    case 2: return 3.0f * t * t * omt;
    case 3: return t * t * t;
    }
    return 0.0f;
}


// d/dt of B_i(t).
inline float bernsteinDeriv(int i, float t)
{
    float omt = 1.0f - t;
    switch (i)
    {
    case 0: return -3.0f * omt * omt;
    case 1: return  3.0f * omt * omt - 6.0f * t * omt;
    case 2: return  6.0f * t * omt   - 3.0f * t * t;
    case 3: return  3.0f * t * t;
    }
    return 0.0f;
}


// Evaluate a single patch at (u, v) in [0,1]^2. Outputs world position and
// the unit surface normal (computed analytically from the partial
// derivatives wrt u and v).
void evaluatePatch(const int patchIndices[16], float u, float v,
                   glm::vec3 & position, glm::vec3 & normal)
{
    glm::vec3 pos {0.0f}, du {0.0f}, dv {0.0f};
    for (int i = 0; i < 4; ++i)
    {
        for (int j = 0; j < 4; ++j)
        {
            glm::vec3 P = controlPoint(patchIndices[i * 4 + j]);
            float Bi  = bernstein(i, u);
            float Bj  = bernstein(j, v);
            float dBi = bernsteinDeriv(i, u);
            float dBj = bernsteinDeriv(j, v);
            pos += Bi  * Bj  * P;
            du  += dBi * Bj  * P;
            dv  += Bi  * dBj * P;
        }
    }
    position = pos;
    glm::vec3 n = glm::cross(du, dv);
    float len = glm::length(n);
    // The patches at the lid top and body bottom have degenerate normals at
    // the pole (one parameter direction collapses to a point). Use a stable
    // fallback there - the next ring of vertices will have proper normals
    // and the smooth shading interpolates across the gap.
    normal = (len > 1e-6f) ? (n / len) : glm::vec3 {0.0f, 0.0f, 1.0f};
}

}  // namespace


Teapot::Teapot(Shader * pShader, const glm::mat4 & model, int patchSegments)
        : Mesh(pShader, model)
{
    const int N = patchSegments;

    auto vertexAt = [&](int patch, int i, int j) {
        float u = static_cast<float>(i) / static_cast<float>(N);
        float v = static_cast<float>(j) / static_cast<float>(N);
        glm::vec3 position, normal;
        evaluatePatch(kPatches[patch], u, v, position, normal);
        return Vertex {position, normal, kColor};
    };

    for (int p = 0; p < kNumPatches; ++p)
    {
        for (int i = 0; i < N; ++i)
        {
            for (int j = 0; j < N; ++j)
            {
                Vertex a = vertexAt(p, i,     j);
                Vertex b = vertexAt(p, i + 1, j);
                Vertex c = vertexAt(p, i + 1, j + 1);
                Vertex d = vertexAt(p, i,     j + 1);

                vertices.push_back(a);
                vertices.push_back(b);
                vertices.push_back(c);

                vertices.push_back(a);
                vertices.push_back(c);
                vertices.push_back(d);
            }
        }
    }

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizei>(vertices.size() * sizeof(Vertex)),
                 vertices.data(),
                 GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}


void Teapot::render(float timeElapsedSinceLastFrame)
{
    pShader->use();
    pShader->setMat4("model", model);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glDrawArrays(GL_TRIANGLES,
                 0,
                 static_cast<GLsizei>(vertices.size()));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}
