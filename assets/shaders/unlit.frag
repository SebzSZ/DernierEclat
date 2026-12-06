#version 330 core

in vec2 vUV;
uniform sampler2D uAlbedo;
uniform bool uHasTexture;
uniform vec2 uTiling;
uniform bool uAlphaMask;
uniform float uAlphaCutoff;

uniform bool uAlphaBlend;
uniform bool uHasOpacityMap;
uniform float uOpacity;
uniform sampler2D uOpacityMap;

float surfaceOpacity(vec2 uv, vec2 dx, vec2 dy) {
    float opacity = uOpacity;
    if (uHasTexture) opacity *= textureGrad(uAlbedo, uv, dx, dy).a;
    if (uHasOpacityMap) opacity *= textureGrad(uOpacityMap, uv, dx, dy).r;
    return opacity;
}

uniform vec3 uColor;
out vec4 fragmentColor;

// Los colores uniformes sRGB se convierten al espacio lineal de la pasada final.
vec3 toLinear(vec3 color) {
    color = max(color, vec3(0.0));
    return mix(
        pow((color + 0.055) / 1.055, vec3(2.4)),
        color / 12.92,
        lessThanEqual(color, vec3(0.04045)));
}

// Unlit omite iluminación y compresión tonal, pero conserva la salida lineal
// que el framebuffer convierte a sRGB. Mask recorta; Blend conserva cobertura.
void main() {
    vec2 uv = vUV * uTiling;
    vec2 dx = dFdx(uv);
    vec2 dy = dFdy(uv);
    float opacity = (uAlphaMask || uAlphaBlend)
        ? surfaceOpacity(uv, dx, dy)
        : 1.0;

    if (uAlphaMask && opacity < uAlphaCutoff)
        discard;

    vec4 albedo = uHasTexture ? textureGrad(uAlbedo, uv, dx, dy) : vec4(1.0);
    vec3 color = toLinear(uColor) * albedo.rgb;

    float outputAlpha = 1.0;
    if (uAlphaBlend) {
        outputAlpha = opacity;
    }
    fragmentColor = vec4(color, outputAlpha);
}
