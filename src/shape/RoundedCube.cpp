#include <cmath>

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include "shape/RoundedCube.h"
#include "util/Shader.h"


namespace
{

inline float powSign(float c, float e)
{
    return std::copysign(std::pow(std::abs(c), e), c);
}

}  // namespace


RoundedCube::RoundedCube(
        Shader * pShader,
        const glm::mat4 & model,
        float squareness,
        int latSegments,
        int lonSegments
)
        : Mesh(pShader, model)
{
    const float kHalfPi = glm::half_pi<float>();
    const float kPi     = glm::pi<float>();
    const float n       = squareness;

    // Implicit form: |x|^(2/n) + |y|^(2/n) + |z|^(2/n) = 1.
    // Outward normal direction at (x,y,z): (sign(x)|x|^(2/n - 1), sign(y)|y|^(2/n - 1), sign(z)|z|^(2/n - 1)).
    const float p = 2.0f / n;     // for n = 0.5, p = 4 (gentle rounded cube)

    auto vertexAt = [&](int i, int j) {
        float u = -kHalfPi + kPi * static_cast<float>(i) / static_cast<float>(latSegments);  // [-pi/2, pi/2]
        float v = -kPi     + 2.0f * kPi * static_cast<float>(j) / static_cast<float>(lonSegments);  // [-pi, pi]
        float cu = std::cos(u), su = std::sin(u);
        float cv = std::cos(v), sv = std::sin(v);

        glm::vec3 pos {
            powSign(cu, n) * powSign(cv, n),
            powSign(cu, n) * powSign(sv, n),
            powSign(su, n)
        };

        glm::vec3 normal {
            powSign(pos.x, p - 1.0f),
            powSign(pos.y, p - 1.0f),
            powSign(pos.z, p - 1.0f)
        };
        float len = glm::length(normal);
        // Fallback for the rare degenerate point at exactly the corners of the parameterization.
        normal = (len > 1e-6f) ? normal / len : glm::normalize(pos);

        return Vertex {pos, normal, kColor};
    };

    for (int i = 0; i < latSegments; ++i)
    {
        for (int j = 0; j < lonSegments; ++j)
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


void RoundedCube::render(float timeElapsedSinceLastFrame)
{
    pShader->use();
    pShader->setMat4("model", model);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}
