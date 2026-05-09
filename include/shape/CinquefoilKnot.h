#ifndef CINQUEFOILKNOT_H
#define CINQUEFOILKNOT_H

#include "shape/TrefoilKnot.h"


/// Cinquefoil knot — the 5-lobed torus knot (p=3, q=5). Same swept-tube
/// geometry as the trefoil, just with different winding numbers, so we
/// inherit TrefoilKnot's implementation and simply lock the (p, q) values
/// in the constructor.
class CinquefoilKnot : public TrefoilKnot
{
public:
    CinquefoilKnot(
            Shader * pShader,
            const glm::mat4 & model,
            float majorRadius  = 1.0f,
            float minorRadius  = 0.28f,
            int   pathSegments = 256,
            int   tubeSegments = 24
    )
            : TrefoilKnot(pShader, model, majorRadius, minorRadius,
                          pathSegments, tubeSegments, 3, 5)
    {
    }

    ~CinquefoilKnot() noexcept override = default;
};


#endif  // CINQUEFOILKNOT_H
