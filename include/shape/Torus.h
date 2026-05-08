#ifndef TORUS_H
#define TORUS_H

#include <glm/glm.hpp>

#include "shape/Mesh.h"


class Shader;


class Torus : public Mesh
{
public:
    Torus(
            Shader * pShader,
            float majorRadius,
            float minorRadius,
            int majorSegments,
            int minorSegments,
            const glm::mat4 & model
    );

    ~Torus() noexcept override = default;

    void render(float timeElapsedSinceLastFrame) override;

private:
    static constexpr glm::vec3 kColor {1.0f, 0.3f, 0.7f};
};


#endif  // TORUS_H
