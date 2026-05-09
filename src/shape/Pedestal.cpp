#include <cmath>

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include "shape/Pedestal.h"
#include "util/Shader.h"


Pedestal::Pedestal(
        Shader * pShader,
        const glm::mat4 & model,
        float radius,
        float height,
        int   segments
)
        : Mesh(pShader, model)
{
    const float kTwoPi = 2.0f * glm::pi<float>();
    const float halfH  = 0.5f * height;

    // Top disk (triangle fan from the center): normal = +Y.
    for (int i = 0; i < segments; ++i)
    {
        float a0 = kTwoPi * static_cast<float>(i)     / static_cast<float>(segments);
        float a1 = kTwoPi * static_cast<float>(i + 1) / static_cast<float>(segments);
        glm::vec3 center {0.0f, halfH, 0.0f};
        glm::vec3 p0 {radius * std::cos(a0), halfH, radius * std::sin(a0)};
        glm::vec3 p1 {radius * std::cos(a1), halfH, radius * std::sin(a1)};
        glm::vec3 n  {0.0f, 1.0f, 0.0f};
        vertices.emplace_back(center, n, kColor);
        vertices.emplace_back(p0,     n, kColor);
        vertices.emplace_back(p1,     n, kColor);
    }

    // Bottom disk: normal = -Y; reverse winding so the face is outward.
    for (int i = 0; i < segments; ++i)
    {
        float a0 = kTwoPi * static_cast<float>(i)     / static_cast<float>(segments);
        float a1 = kTwoPi * static_cast<float>(i + 1) / static_cast<float>(segments);
        glm::vec3 center {0.0f, -halfH, 0.0f};
        glm::vec3 p0 {radius * std::cos(a0), -halfH, radius * std::sin(a0)};
        glm::vec3 p1 {radius * std::cos(a1), -halfH, radius * std::sin(a1)};
        glm::vec3 n  {0.0f, -1.0f, 0.0f};
        vertices.emplace_back(center, n, kColor);
        vertices.emplace_back(p1,     n, kColor);  // swapped order vs top disk
        vertices.emplace_back(p0,     n, kColor);
    }

    // Cylindrical side: smooth normals (radial outward).
    for (int i = 0; i < segments; ++i)
    {
        float a0 = kTwoPi * static_cast<float>(i)     / static_cast<float>(segments);
        float a1 = kTwoPi * static_cast<float>(i + 1) / static_cast<float>(segments);
        float c0 = std::cos(a0), s0 = std::sin(a0);
        float c1 = std::cos(a1), s1 = std::sin(a1);
        glm::vec3 n0 {c0, 0.0f, s0};
        glm::vec3 n1 {c1, 0.0f, s1};
        glm::vec3 a {radius * c0,  halfH, radius * s0};
        glm::vec3 b {radius * c1,  halfH, radius * s1};
        glm::vec3 c {radius * c1, -halfH, radius * s1};
        glm::vec3 d {radius * c0, -halfH, radius * s0};

        vertices.emplace_back(a, n0, kColor);
        vertices.emplace_back(d, n0, kColor);
        vertices.emplace_back(c, n1, kColor);

        vertices.emplace_back(a, n0, kColor);
        vertices.emplace_back(c, n1, kColor);
        vertices.emplace_back(b, n1, kColor);
    }

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizei>(vertices.size() * sizeof(Vertex)),
                 vertices.data(),
                 GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}


void Pedestal::render(float timeElapsedSinceLastFrame)
{
    pShader->use();
    pShader->setMat4("model", model);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}
