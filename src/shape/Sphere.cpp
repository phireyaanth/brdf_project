#include <cmath>

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include "shape/Sphere.h"
#include "util/Shader.h"


Sphere::Sphere(
        Shader * pShader,
        const glm::vec3 & center,
        float radius,
        const glm::vec3 & color,
        const glm::mat4 & model,
        int latSegments,
        int lonSegments
)
        : Mesh(pShader, model)
{
    const float kPi = glm::pi<float>();

    auto vertexAt = [&](int i, int j) {
        // i in [0, lat], j in [0, lon]
        float theta = kPi * static_cast<float>(i) / static_cast<float>(latSegments);            // [0, pi]
        float phi   = 2.0f * kPi * static_cast<float>(j) / static_cast<float>(lonSegments);     // [0, 2pi]
        float st = std::sin(theta);
        float ct = std::cos(theta);
        float sp = std::sin(phi);
        float cp = std::cos(phi);
        glm::vec3 unit {st * cp, st * sp, ct};
        glm::vec3 position = center + radius * unit;
        return Vertex {position, unit, color};
    };

    for (int i = 0; i < latSegments; ++i)
    {
        for (int j = 0; j < lonSegments; ++j)
        {
            Vertex a = vertexAt(i, j);
            Vertex b = vertexAt(i + 1, j);
            Vertex c = vertexAt(i + 1, j + 1);
            Vertex d = vertexAt(i, j + 1);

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


void Sphere::render(float timeElapsedSinceLastFrame)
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
