#include <cmath>

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include "shape/Cylinder.h"
#include "util/Shader.h"


Cylinder::Cylinder(
        Shader * pShader,
        float radius,
        float height,
        int segments,
        const glm::mat4 & model
)
        : Mesh(pShader, model)
{
    const float kTwoPi = 2.0f * glm::pi<float>();
    const float zTop = 0.5f * height;
    const float zBot = -0.5f * height;

    auto sidePos = [&](int i, float z) {
        float u = kTwoPi * static_cast<float>(i) / static_cast<float>(segments);
        return glm::vec3 {radius * std::cos(u), radius * std::sin(u), z};
    };

    auto sideNormal = [&](int i) {
        float u = kTwoPi * static_cast<float>(i) / static_cast<float>(segments);
        return glm::vec3 {std::cos(u), std::sin(u), 0.0f};
    };

    // Side: per-vertex radial normals give smooth shading around the curve.
    for (int i = 0; i < segments; ++i)
    {
        glm::vec3 nA = sideNormal(i);
        glm::vec3 nB = sideNormal(i + 1);

        glm::vec3 a {sidePos(i, zBot)};
        glm::vec3 b {sidePos(i + 1, zBot)};
        glm::vec3 c {sidePos(i + 1, zTop)};
        glm::vec3 d {sidePos(i, zTop)};

        vertices.emplace_back(a, nA, kColor);
        vertices.emplace_back(b, nB, kColor);
        vertices.emplace_back(c, nB, kColor);

        vertices.emplace_back(a, nA, kColor);
        vertices.emplace_back(c, nB, kColor);
        vertices.emplace_back(d, nA, kColor);
    }

    // Top cap: triangle fan from center, CCW when viewed from +z.
    glm::vec3 nTop {0.0f, 0.0f, 1.0f};
    glm::vec3 cTop {0.0f, 0.0f, zTop};
    for (int i = 0; i < segments; ++i)
    {
        glm::vec3 p0 {sidePos(i, zTop)};
        glm::vec3 p1 {sidePos(i + 1, zTop)};
        vertices.emplace_back(cTop, nTop, kColor);
        vertices.emplace_back(p0, nTop, kColor);
        vertices.emplace_back(p1, nTop, kColor);
    }

    // Bottom cap: reversed winding so CCW points -z.
    glm::vec3 nBot {0.0f, 0.0f, -1.0f};
    glm::vec3 cBot {0.0f, 0.0f, zBot};
    for (int i = 0; i < segments; ++i)
    {
        glm::vec3 p0 {sidePos(i, zBot)};
        glm::vec3 p1 {sidePos(i + 1, zBot)};
        vertices.emplace_back(cBot, nBot, kColor);
        vertices.emplace_back(p1, nBot, kColor);
        vertices.emplace_back(p0, nBot, kColor);
    }

    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizei>(vertices.size() * sizeof(Vertex)),
                 vertices.data(),
                 GL_STATIC_DRAW);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
}


void Cylinder::render(float timeElapsedSinceLastFrame)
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
