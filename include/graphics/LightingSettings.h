#pragma once

struct LightingSettings {
    static constexpr unsigned int MaxDirectionalLights = 1;
    static constexpr unsigned int MaxPointLights = 4;
    static constexpr unsigned int MaxSpotLights = 4;
    int resolution = 1024;
    bool filtered = true;
    // Separación de los taps PCF en texeles de un mapa de referencia de 1024.
    float filterRadius = 1.0f;
};
