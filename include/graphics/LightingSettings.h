#pragma once

struct LightingSettings {
    static constexpr unsigned int MaxDirectionalLights = 1;
    static constexpr unsigned int MaxPointLights = 8;
    static constexpr unsigned int MaxSpotLights = 8;

    // Píxeles por lado; por cara en los cubemaps.
    int resolution = 1024;
    // PCF de nueve comparaciones.
    bool filtered = true;
};
