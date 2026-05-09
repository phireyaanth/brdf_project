#ifndef MOBIUSSTRIP_H
#define MOBIUSSTRIP_H

#include <glm/glm.hpp>

#include "shape/Mesh.h"


class Shader;


/// Parametric Mobius strip. One-sided ribbon with a half-twist - smooth
/// normals everywhere, dramatic curvature variation, distinct from any
/// closed surface in the scene.
class MobiusStrip : public Mesh
{
public:
    MobiusStrip(
            Shader * pShader,
            const glm::mat4 & model,
            float majorRadius = 1.0f,
            float width       = 0.6f,
            int   pathSegments  = 192,
            int   widthSegments = 12
    );

    ~MobiusStrip() noexcept override = default;

    void render(float timeElapsedSinceLastFrame) override;

private:
    static constexpr glm::vec3 kColor {1.0f, 1.0f, 1.0f};
};


#endif  // MOBIUSSTRIP_H
