// Standalone test for the MERL loader (Phase 5 / Phase 6 verification).
// Builds as a separate executable; does not need an OpenGL context.
//
// Usage:
//     ./build/test_merl_load BRDFDatabase/brdfs/red-plastic.binary

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include "brdf/MerlBRDF.h"


namespace
{

void printSample(const char * label, const MerlBRDF & brdf,
                 const glm::vec3 & l, const glm::vec3 & v, const glm::vec3 & n)
{
    glm::vec3 f = brdf.evaluate(l, v, n);
    std::printf("  %-30s  rgb = (%.6f, %.6f, %.6f)\n", label, f.r, f.g, f.b);
}

}  // namespace


int main(int argc, char ** argv)
{
    const char * path = (argc > 1)
        ? argv[1]
        : "BRDFDatabase/brdfs/red-plastic.binary";

    std::printf("Loading %s ...\n", path);

    MerlBRDF brdf {path};
    std::printf("OK. interleaved float count = %zu (expected %d)\n",
                brdf.interleavedData().size(),
                3 * MerlBRDF::kSamples);

    // Direct table samples.
    glm::vec3 specPeak = brdf.sample(0, 0, 0);
    glm::vec3 mid      = brdf.sample(MerlBRDF::kThetaH / 2,
                                     MerlBRDF::kThetaD / 2,
                                     MerlBRDF::kPhiD   / 2);
    glm::vec3 corner   = brdf.sample(MerlBRDF::kThetaH - 1,
                                     MerlBRDF::kThetaD - 1,
                                     MerlBRDF::kPhiD   - 1);

    std::printf("\nDirect sample(thetaH_i, thetaD_i, phiD_i):\n");
    std::printf("  (0,0,0) [specular peak]   rgb = (%.6f, %.6f, %.6f)\n",
                specPeak.r, specPeak.g, specPeak.b);
    std::printf("  (45,45,90) [mid]          rgb = (%.6f, %.6f, %.6f)\n",
                mid.r, mid.g, mid.b);
    std::printf("  (89,89,179) [corner]      rgb = (%.6f, %.6f, %.6f)\n",
                corner.r, corner.g, corner.b);

    // (l, v, n) test cases mirroring the spec's Phase 6 verification.
    constexpr float deg = glm::pi<float>() / 180.0f;
    glm::vec3 n = glm::vec3(0.0f, 0.0f, 1.0f);

    std::printf("\nevaluate(l, v, n):\n");
    {
        glm::vec3 l = n;
        glm::vec3 v = n;
        printSample("retro-zenith (l=v=n)", brdf, l, v, n);
    }
    {
        // Perfect mirror reflection at 45 deg incidence.
        float a = 45.0f * deg;
        glm::vec3 l(std::sin(a), 0.0f, std::cos(a));
        glm::vec3 v(-std::sin(a), 0.0f, std::cos(a));
        printSample("mirror reflection at 45 deg", brdf, l, v, n);
    }
    {
        float a = 85.0f * deg;
        glm::vec3 l(std::sin(a), 0.0f, std::cos(a));
        glm::vec3 v(0.0f, 0.0f, 1.0f);
        printSample("grazing 85 deg, view at zenith", brdf, l, v, n);
    }
    {
        // Diffuse-ish: spread between l and v, neither aligned with reflection.
        glm::vec3 l = glm::normalize(glm::vec3(0.3f, 0.0f, 0.95f));
        glm::vec3 v = glm::normalize(glm::vec3(0.0f, 0.3f, 0.95f));
        printSample("near-zenith diffuse-ish", brdf, l, v, n);
    }

    return EXIT_SUCCESS;
}
