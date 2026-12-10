#pragma once

#include <algorithm>
#include <cmath>

#include "game/LabyrinthData.h"

namespace LabyrinthNavigation {
    inline glm::vec2 xz(const glm::vec3& p) {
        return {p.x, p.z};
    }
    // Intersección segmento-AABB XZ, expandida por el radio del agente.
    inline bool clear(glm::vec2 a, glm::vec2 b, float radius = 0.0f) {
        // Los datos de pared están en las unidades originales de Unity.
        const float scale = LabyrinthConfig::WorldScale;
        a /= scale;
        b /= scale;
        radius /= scale;
        const auto d = b - a;
        for (const auto& box : LabyrinthData::Walls) {
            const auto lo = xz(box.min) - glm::vec2(radius);
            const auto hi = xz(box.max) + glm::vec2(radius);
            float enter = 0, exit = 1;
            for (int i = 0; i < 2; ++i) {
                if (std::abs(d[i]) < 1e-6f) {
                    if (a[i] < lo[i] || a[i] > hi[i]) {
                        enter = 2;
                        break;
                    }
                } else {
                    float t0 = (lo[i] - a[i]) / d[i];
                    float t1 = (hi[i] - a[i]) / d[i];
                    if (t0 > t1)
                        std::swap(t0, t1);
                    enter = std::max(enter, t0);
                    exit = std::min(exit, t1);
                }
                if (enter > exit)
                    break;
            }
            if (enter <= exit)
                return false;
        }
        return true;
    }
}
