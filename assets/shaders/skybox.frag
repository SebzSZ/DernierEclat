#version 330 core

in vec3 vDirection;
out vec4 fragmentColor;

uniform samplerCube uSkybox;
uniform vec3 uColor;
uniform float uIntensity;

// Misma conversion del tinte que unlit.frag.
vec3 toLinear(vec3 color) {
    color = max(color, vec3(0.0));
    return mix(
        pow((color + 0.055) / 1.055, vec3(2.4)),
        color / 12.92,
        lessThanEqual(color, vec3(0.04045)));
}

void main() {
    // El cubemap sRGB se decodifica por hardware. Salida lineal al framebuffer sRGB.
    vec3 color = texture(uSkybox, vDirection).rgb * toLinear(uColor) * max(uIntensity, 0.0);
    fragmentColor = vec4(color, 1.0);
}
