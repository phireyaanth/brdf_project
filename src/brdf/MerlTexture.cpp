#include <cstdio>

#include <glad/glad.h>

#include "brdf/MerlTexture.h"


MerlTexture::MerlTexture(const MerlBRDF & brdf)
{
    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_3D, textureId);

    // (width, height, depth) = (phi_d, theta_d, theta_h) — innermost-to-outermost
    // index in MerlBRDF::interleavedData(), so we can upload directly.
    glTexImage3D(GL_TEXTURE_3D,
                 /*level=*/0,
                 /*internalFormat=*/GL_RGB32F,
                 /*width=*/MerlBRDF::kPhiD,
                 /*height=*/MerlBRDF::kThetaD,
                 /*depth=*/MerlBRDF::kThetaH,
                 /*border=*/0,
                 /*format=*/GL_RGB,
                 /*type=*/GL_FLOAT,
                 brdf.interleavedData().data());

    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glBindTexture(GL_TEXTURE_3D, 0);

    if (GLenum err = glGetError(); err != GL_NO_ERROR)
    {
        std::fprintf(stderr,
                     "MerlTexture: GL error 0x%04X uploading %s\n",
                     err,
                     brdf.sourceFile().c_str());
    }
}


MerlTexture::~MerlTexture()
{
    if (textureId != 0)
    {
        glDeleteTextures(1, &textureId);
    }
}


MerlTexture::MerlTexture(MerlTexture && other) noexcept
    : textureId {other.textureId}
{
    other.textureId = 0;
}


MerlTexture & MerlTexture::operator=(MerlTexture && other) noexcept
{
    if (this != &other)
    {
        if (textureId != 0)
        {
            glDeleteTextures(1, &textureId);
        }
        textureId = other.textureId;
        other.textureId = 0;
    }
    return *this;
}


void MerlTexture::bind(unsigned int unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_3D, textureId);
}
