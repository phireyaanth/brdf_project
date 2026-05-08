#ifndef BRDF_LIGHT_H
#define BRDF_LIGHT_H

#include <glm/glm.hpp>


struct PointLight
{
    glm::vec3 position {0.0f, 0.0f, 0.0f};
    glm::vec3 color {1.0f, 1.0f, 1.0f};
    float intensity {1.0f};
};


struct DirectionalLight
{
    // Direction the light points (away from the source).
    glm::vec3 direction {0.0f, -1.0f, 0.0f};
    glm::vec3 color {1.0f, 1.0f, 1.0f};
    float intensity {1.0f};
};


#endif  // BRDF_LIGHT_H
