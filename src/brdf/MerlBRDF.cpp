#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include "brdf/MerlBRDF.h"


namespace
{

constexpr double kHalfPi = glm::half_pi<double>();
constexpr double kPi     = glm::pi<double>();


// Mirror of theta_half_index() from MERL's BRDFRead.cpp. Non-linear sqrt warp.
int thetaHalfIndex(double thetaHalf)
{
    if (thetaHalf <= 0.0)
    {
        return 0;
    }
    double deg = (thetaHalf / kHalfPi) * MerlBRDF::kThetaH;
    int idx = static_cast<int>(std::sqrt(deg * MerlBRDF::kThetaH));
    return std::clamp(idx, 0, MerlBRDF::kThetaH - 1);
}


int thetaDiffIndex(double thetaDiff)
{
    int idx = static_cast<int>(thetaDiff / kHalfPi * MerlBRDF::kThetaD);
    return std::clamp(idx, 0, MerlBRDF::kThetaD - 1);
}


int phiDiffIndex(double phiDiff)
{
    // Reciprocity fold: BRDF unchanged under phi_diff -> phi_diff + pi.
    if (phiDiff < 0.0)
    {
        phiDiff += kPi;
    }
    int idx = static_cast<int>(phiDiff / kPi * MerlBRDF::kPhiD);
    return std::clamp(idx, 0, MerlBRDF::kPhiD - 1);
}

}  // namespace


MerlBRDF::MerlBRDF(const std::string & file)
    : filename {file}
{
    std::FILE * fp = std::fopen(file.c_str(), "rb");
    if (!fp)
    {
        throw std::runtime_error("MerlBRDF: failed to open " + file);
    }

    std::int32_t dims[3] {};
    if (std::fread(dims, sizeof(std::int32_t), 3, fp) != 3)
    {
        std::fclose(fp);
        throw std::runtime_error("MerlBRDF: failed to read header from " + file);
    }

    if (dims[0] != kThetaH || dims[1] != kThetaD || dims[2] != kPhiD)
    {
        std::fclose(fp);
        throw std::runtime_error(
            "MerlBRDF: unexpected dimensions in " + file + " (got "
            + std::to_string(dims[0]) + "x" + std::to_string(dims[1]) + "x"
            + std::to_string(dims[2]) + ", expected 90x90x180)");
    }

    // File stores three planes: all R doubles, then all G, then all B.
    std::vector<double> raw(static_cast<std::size_t>(3) * kSamples);
    if (std::fread(raw.data(), sizeof(double), raw.size(), fp) != raw.size())
    {
        std::fclose(fp);
        throw std::runtime_error("MerlBRDF: short read on data section of " + file);
    }
    std::fclose(fp);

    const double * planeR = raw.data();
    const double * planeG = raw.data() + static_cast<std::size_t>(kSamples);
    const double * planeB = raw.data() + static_cast<std::size_t>(2) * kSamples;

    rgbInterleaved.resize(static_cast<std::size_t>(3) * kSamples);
    for (std::size_t i = 0; i < static_cast<std::size_t>(kSamples); ++i)
    {
        // Apply MERL scale factors. Negative values ("below horizon" in the
        // reference reader) are clamped to 0 so the texture stays well-behaved.
        double r = planeR[i] * kScaleR;
        double g = planeG[i] * kScaleG;
        double b = planeB[i] * kScaleB;
        rgbInterleaved[3 * i + 0] = static_cast<float>(std::max(r, 0.0));
        rgbInterleaved[3 * i + 1] = static_cast<float>(std::max(g, 0.0));
        rgbInterleaved[3 * i + 2] = static_cast<float>(std::max(b, 0.0));
    }
}


glm::vec3 MerlBRDF::sample(int thetaH_idx, int thetaD_idx, int phiD_idx) const
{
    thetaH_idx = std::clamp(thetaH_idx, 0, kThetaH - 1);
    thetaD_idx = std::clamp(thetaD_idx, 0, kThetaD - 1);
    phiD_idx   = std::clamp(phiD_idx,   0, kPhiD   - 1);

    std::size_t flat = static_cast<std::size_t>(phiD_idx)
                     + static_cast<std::size_t>(thetaD_idx) * kPhiD
                     + static_cast<std::size_t>(thetaH_idx) * kPhiD * kThetaD;

    return glm::vec3 {
        rgbInterleaved[3 * flat + 0],
        rgbInterleaved[3 * flat + 1],
        rgbInterleaved[3 * flat + 2],
    };
}


glm::vec3 MerlBRDF::evaluate(const glm::vec3 & l, const glm::vec3 & v, const glm::vec3 & n) const
{
    glm::vec3 ln = glm::normalize(l);
    glm::vec3 vn = glm::normalize(v);
    glm::vec3 nn = glm::normalize(n);

    glm::vec3 h = glm::normalize(ln + vn);
    double thetaH = std::acos(glm::clamp(glm::dot(h, nn), -1.0f, 1.0f));

    // Build orthonormal frame around h. Pick a reference axis not parallel to h.
    glm::vec3 ref = (std::abs(h.z) < 0.9f) ? glm::vec3(0.0f, 0.0f, 1.0f)
                                           : glm::vec3(1.0f, 0.0f, 0.0f);
    glm::vec3 t = glm::normalize(glm::cross(ref, h));
    glm::vec3 b = glm::normalize(glm::cross(h, t));

    float lx = glm::dot(ln, t);
    float ly = glm::dot(ln, b);
    float lz = glm::dot(ln, h);

    double thetaD = std::acos(glm::clamp(static_cast<double>(lz), -1.0, 1.0));
    double phiD   = std::atan2(static_cast<double>(ly), static_cast<double>(lx));

    return sample(thetaHalfIndex(thetaH), thetaDiffIndex(thetaD), phiDiffIndex(phiD));
}
