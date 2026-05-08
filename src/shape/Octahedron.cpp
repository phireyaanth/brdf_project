#include <fstream>
#include <stdexcept>

#include <glm/glm.hpp>

#include "shape/Octahedron.h"
#include "util/Shader.h"


Octahedron::Octahedron(
        Shader * pShader,
        const std::string & vertexFile,
        const glm::mat4 & model
)
        : Mesh(pShader, model)
{
    if (std::ifstream fin {vertexFile})
    {
        glm::vec3 v1;
        glm::vec3 v2;
        glm::vec3 v3;

        while (fin >> v1.x >> v1.y >> v1.z >> v2.x >> v2.y >> v2.z >> v3.x >> v3.y >> v3.z)
        {
            glm::vec3 fn = glm::normalize(glm::cross(v2 - v1, v3 - v2));
            vertices.emplace_back(v1, fn, kColor);
            vertices.emplace_back(v2, fn, kColor);
            vertices.emplace_back(v3, fn, kColor);
        }
    }
    else
    {
        throw std::runtime_error("failed to open " + vertexFile);
    }

    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizei>(vertices.size() * sizeof(Vertex)),
                 vertices.data(),
                 GL_STATIC_DRAW);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
}


void Octahedron::render(float timeElapsedSinceLastFrame)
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
