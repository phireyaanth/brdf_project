#ifndef SPHERE_H
#define SPHERE_H

#include <glm/glm.hpp>

#include "shape/Mesh.h"


class Shader;


class Sphere : public Mesh
{
public:
    Sphere(
            Shader * pShader,
            const glm::vec3 & center,
            float radius,
            const glm::vec3 & color,
            const glm::mat4 & model,
            int latSegments = 48,
            int lonSegments = 64
    );

    ~Sphere() noexcept override = default;

    void render(float timeElapsedSinceLastFrame) override;
};


#endif  // SPHERE_H
