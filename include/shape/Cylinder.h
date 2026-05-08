#ifndef CYLINDER_H
#define CYLINDER_H

#include <glm/glm.hpp>

#include "shape/Mesh.h"


class Shader;


class Cylinder : public Mesh
{
public:
    Cylinder(
            Shader * pShader,
            float radius,
            float height,
            int segments,
            const glm::mat4 & model
    );

    ~Cylinder() noexcept override = default;

    void render(float timeElapsedSinceLastFrame) override;

private:
    static constexpr glm::vec3 kColor {0.3f, 1.0f, 0.4f};
};


#endif  // CYLINDER_H
