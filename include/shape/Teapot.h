#ifndef TEAPOT_H
#define TEAPOT_H

#include <glm/glm.hpp>

#include "shape/Mesh.h"


class Shader;


/// Newell's Utah teapot (1975) procedurally generated from public-domain
/// Bezier patch data. CPU-evaluated cubic Bezier patches stitched into
/// triangles - smooth normals everywhere so measured BRDFs show their full
/// character on body / spout / handle / lid.
class Teapot : public Mesh
{
public:
    Teapot(
            Shader * pShader,
            const glm::mat4 & model,
            int patchSegments = 12   // grid resolution per patch in each direction
    );

    ~Teapot() noexcept override = default;

    void render(float timeElapsedSinceLastFrame) override;

private:
    static constexpr glm::vec3 kColor {1.0f, 1.0f, 1.0f};  // unused with MERL but required by Vertex
};


#endif  // TEAPOT_H
