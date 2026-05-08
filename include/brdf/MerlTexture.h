#ifndef BRDF_MERL_TEXTURE_H
#define BRDF_MERL_TEXTURE_H

#include "brdf/MerlBRDF.h"


// Wraps a GL_TEXTURE_3D containing a MERL BRDF, ready for shader sampling.
//
// Texture layout matches MerlBRDF::interleavedData() exactly:
//     (width, height, depth) = (kPhiD, kThetaD, kThetaH) = (180, 90, 90)
//     internal format        = GL_RGB32F
//     filtering              = GL_LINEAR (trilinear)
//     wrap                   = GL_CLAMP_TO_EDGE on all axes
//
// Shader sampling coordinate mapping:
//     uvw.s = phi_d   / pi              in [0, 1]
//     uvw.t = theta_d / (pi/2)          in [0, 1]
//     uvw.r = sqrt(theta_h / (pi/2))    in [0, 1]   (MERL's sqrt warp)
//
// Construction requires a current GL context. Non-copyable; movable.
class MerlTexture
{
public:
    explicit MerlTexture(const MerlBRDF & brdf);
    ~MerlTexture();

    MerlTexture(const MerlTexture &)             = delete;
    MerlTexture & operator=(const MerlTexture &) = delete;

    MerlTexture(MerlTexture && other) noexcept;
    MerlTexture & operator=(MerlTexture && other) noexcept;

    // Activate texture unit `unit` and bind this 3D texture there.
    void bind(unsigned int unit) const;

    unsigned int id() const { return textureId; }

private:
    // GLuint is unsigned int on every platform we target; using the plain type
    // here keeps <glad/glad.h> out of the public header.
    unsigned int textureId {0};
};


#endif  // BRDF_MERL_TEXTURE_H
