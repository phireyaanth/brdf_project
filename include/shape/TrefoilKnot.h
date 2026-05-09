#ifndef TREFOILKNOT_H
#define TREFOILKNOT_H

#include <glm/glm.hpp>

#include "shape/Mesh.h"


class Shader;


/// Trefoil knot (torus knot with p=2, q=3) realized as a tube swept along the
/// knot curve. Smooth normals everywhere; the curving / twisting curvature
/// is ideal for showing how a measured BRDF varies across angle.
class TrefoilKnot : public Mesh
{
public:
    TrefoilKnot(
            Shader * pShader,
            const glm::mat4 & model,
            float majorRadius = 1.0f,    // radius of central torus path
            float minorRadius = 0.3f,    // tube cross-section radius
            int   pathSegments = 192,
            int   tubeSegments = 24,
            int   p = 2,
            int   q = 3
    );

    ~TrefoilKnot() noexcept override = default;

    void render(float timeElapsedSinceLastFrame) override;

private:
    static constexpr glm::vec3 kColor {1.0f, 1.0f, 1.0f};
};


#endif  // TREFOILKNOT_H
