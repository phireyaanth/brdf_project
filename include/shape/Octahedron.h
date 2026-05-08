#ifndef OCTAHEDRON_H
#define OCTAHEDRON_H

#include <string>

#include <glm/glm.hpp>

#include "shape/Mesh.h"


class Shader;


class Octahedron : public Mesh
{
public:
    Octahedron(Shader * pShader, const std::string & vertexFile, const glm::mat4 & model);

    ~Octahedron() noexcept override = default;

    void render(float timeElapsedSinceLastFrame) override;

private:
    static constexpr glm::vec3 kColor {0.2f, 0.85f, 1.0f};
};


#endif  // OCTAHEDRON_H
