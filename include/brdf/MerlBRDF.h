#ifndef BRDF_MERL_BRDF_H
#define BRDF_MERL_BRDF_H

#include <string>
#include <vector>

#include <glm/glm.hpp>


// Loader for a single MERL .binary BRDF file (Matusik et al. 2003).
//
// File layout: 12-byte header (3 little-endian int32s = dims), followed by
// 3 * 90 * 90 * 180 little-endian doubles. The doubles are stored in three
// planes (all reds, then all greens, then all blues), with flat indexing
//
//     ind = phi_d_idx
//         + theta_d_idx  * 180
//         + theta_h_idx  * 180 * 90
//
// where theta_h, theta_d span [0, pi/2] and phi_d spans [0, pi] (folded to
// half range via reciprocity). theta_h is sampled with the Rusinkiewicz
// sqrt warp; theta_d and phi_d are uniform.
//
// On load we apply MERL's per-channel scale factors (see SCALE_R/G/B) and
// repack to RGB-interleaved floats so the data is ready for glTexImage3D
// upload in Phase 7. The natural texture layout matches the file's flat
// indexing: width = phi_d (180), height = theta_d (90), depth = theta_h (90).
class MerlBRDF
{
public:
    static constexpr int kThetaH = 90;
    static constexpr int kThetaD = 90;
    static constexpr int kPhiD   = 180;
    static constexpr int kSamples = kThetaH * kThetaD * kPhiD;

    static constexpr double kScaleR = 1.0  / 1500.0;
    static constexpr double kScaleG = 1.15 / 1500.0;
    static constexpr double kScaleB = 1.66 / 1500.0;

    explicit MerlBRDF(const std::string & filename);

    // BRDF value by integer table indices. No bounds checks beyond clamping.
    glm::vec3 sample(int thetaH_idx, int thetaD_idx, int phiD_idx) const;

    // BRDF value for given world-space (l, v, n) unit vectors. Performs the
    // Rusinkiewicz conversion on CPU; matches the GLSL evaluateMERL() in
    // merl.frag.glsl up to nearest-neighbour vs. trilinear sampling.
    glm::vec3 evaluate(const glm::vec3 & l, const glm::vec3 & v, const glm::vec3 & n) const;

    // RGB-interleaved float data, ready for glTexImage3D with
    // (width, height, depth) = (kPhiD, kThetaD, kThetaH), GL_RGB, GL_FLOAT.
    const std::vector<float> & interleavedData() const { return rgbInterleaved; }

    const std::string & sourceFile() const { return filename; }

private:
    std::string filename;
    std::vector<float> rgbInterleaved;  // 3 * kSamples floats, RGB-interleaved
};


#endif  // BRDF_MERL_BRDF_H
