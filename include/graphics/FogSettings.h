#pragma once

#include <glm/vec3.hpp>

struct FogSettings {
    bool enabled = false;
    glm::vec3 color{0.5f, 0.5f, 0.4f};
    float density = 1.5f;
    float gradient = 2.0f;
    float skyDistance = 25.0f;
};
