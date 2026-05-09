#include <cmath>

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include "shape/MobiusStrip.h"
#include "util/Shader.h"


// Parametric form (centered on the origin, lying in the xy-plane with a half-twist):
//   M(u, v) = ((R + v cos(u/2)) cos(u),
//              (R + v cos(u/2)) sin(u),
//               v sin(u/2))
//   for u in [0, 2*pi], v in [-w/2, w/2].
//
// Going once around (u: 0 -> 2pi) ends at the same spatial point but on the
// "other side" of the strip - that's the half-twist that makes it one-sided.
// We don't wrap the index in the path direction, so the strip is rendered
// as an open ribbon, which avoids a normal-flipped seam at u=0/2pi.
MobiusStrip::MobiusStrip(
        Shader * pShader,
        const glm::mat4 & model,
        float majorRadius,
        float width,
        int   pathSegments,
        int   widthSegments
)
        : Mesh(pShader, model)
{
    const float kTwoPi = 2.0f * glm::pi<float>();
    const float halfW  = 0.5f * width;
    const float R      = majorRadius;

    auto evalAt = [&](float u, float v) {
        float halfU = 0.5f * u;
        float ch = std::cos(halfU), sh = std::sin(halfU);
        float cu = std::cos(u),     su = std::sin(u);
        float radial = R + v * ch;

        glm::vec3 pos {radial * cu, radial * su, v * sh};

        // Partial derivatives.
        glm::vec3 dMdu {
            -0.5f * v * sh * cu - radial * su,
            -0.5f * v * sh * su + radial * cu,
             0.5f * v * ch
        };
        glm::vec3 dMdv {ch * cu, ch * su, sh};

        glm::vec3 normal = glm::cross(dMdu, dMdv);
        float len = glm::length(normal);
        normal = (len > 1e-6f) ? normal / len : glm::vec3 {0.0f, 0.0f, 1.0f};

        return Vertex {pos, normal, kColor};
    };

    auto vertexAt = [&](int i, int j) {
        float u = kTwoPi * static_cast<float>(i) / static_cast<float>(pathSegments);
        float v = -halfW + width * static_cast<float>(j) / static_cast<float>(widthSegments);
        return evalAt(u, v);
    };

    for (int i = 0; i < pathSegments; ++i)
    {
        for (int j = 0; j < widthSegments; ++j)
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


void MobiusStrip::render(float timeElapsedSinceLastFrame)
{
    pShader->use();
    pShader->setMat4("model", model);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}
