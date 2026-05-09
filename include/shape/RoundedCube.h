#ifndef ROUNDEDCUBE_H
#define ROUNDEDCUBE_H

#include <glm/glm.hpp>

#include "shape/Mesh.h"


class Shader;


/// Rounded cube (superellipsoid with squareness exponent ~0.5). Smooth normals
/// everywhere - the BRDF can show its full character on the curved corners
/// while the flat-ish faces still read "cubey".
class RoundedCube : public Mesh
{
public:
    RoundedCube(
            Shader * pShader,
            const glm::mat4 & model,
            float squareness = 0.5f,   // 1.0 = sphere, ~0.5 = rounded cube, ~0.1 = sharp cube
            int latSegments = 64,
            int lonSegments = 64
    );

    ~RoundedCube() noexcept override = default;

    void render(float timeElapsedSinceLastFrame) override;

private:
    static constexpr glm::vec3 kColor {1.0f, 1.0f, 1.0f};
};


#endif  // ROUNDEDCUBE_H
