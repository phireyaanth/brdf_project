#include <cmath>

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include "shape/Torus.h"
#include "util/Shader.h"


Torus::Torus(
        Shader * pShader,
        float majorRadius,
        float minorRadius,
        int majorSegments,
        int minorSegments,
        const glm::mat4 & model
)
        : Mesh(pShader, model)
{
    const float kTwoPi = 2.0f * glm::pi<float>();

    auto vertexAt = [&](int i, int j) {
        float u = kTwoPi * static_cast<float>(i) / static_cast<float>(majorSegments);
        float v = kTwoPi * static_cast<float>(j) / static_cast<float>(minorSegments);
        float cu = std::cos(u);
        float su = std::sin(u);
        float cv = std::cos(v);
        float sv = std::sin(v);
        glm::vec3 position {(majorRadius + minorRadius * cv) * cu,
                            (majorRadius + minorRadius * cv) * su,
                            minorRadius * sv};
        glm::vec3 normal {cv * cu, cv * su, sv};
        return Vertex {position, normal, kColor};
    };

    for (int i = 0; i < majorSegments; ++i)
    {
        for (int j = 0; j < minorSegments; ++j)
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


void Torus::render(float timeElapsedSinceLastFrame)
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
