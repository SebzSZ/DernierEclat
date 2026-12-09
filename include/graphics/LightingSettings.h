#pragma once

struct LightingSettings {
    static constexpr unsigned int MaxDirectionalLights = 1;
    static constexpr unsigned int MaxPointLights = 4;
    static constexpr unsigned int MaxSpotLights = 4;
    int resolution = 1024;
    bool filtered = true;
    float filterRadius = 1.0f;
};
