#ifndef PEDESTAL_H
#define PEDESTAL_H

#include <glm/glm.hpp>

#include "shape/Mesh.h"


class Shader;


/// Low circular platform / disk used in showcase mode as a "table" beneath
/// the active shape. Procedurally generated short cylinder with smooth side
/// normals and flat top/bottom.
class Pedestal : public Mesh
{
public:
    Pedestal(
            Shader * pShader,
            const glm::mat4 & model,
            float radius   = 1.2f,
            float height   = 0.15f,
            int   segments = 64
    );

    ~Pedestal() noexcept override = default;

    void render(float timeElapsedSinceLastFrame) override;

private:
    static constexpr glm::vec3 kColor {1.0f, 1.0f, 1.0f};
};


#endif  // PEDESTAL_H
