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

void alphaTest() {
    if (uAlphaMask && uHasTexture && texture(uAlbedo,vUV*uTiling).a<uAlphaCutoff)
        discard;
}

uniform vec3 uColor;
out vec4 fragmentColor;

// Los colores uniformes sRGB se convierten al espacio lineal de la pasada final.
vec3 toLinear(vec3 color) {
    color = max(color, vec3(0.0));
    return mix(pow((color + 0.055) / 1.055, vec3(2.4)), color / 12.92,
               lessThanEqual(color, vec3(0.04045)));
}

// Unlit omite iluminación y compresión tonal, pero conserva la salida lineal
// que el framebuffer convierte a sRGB. La salida siempre es opaca.
void main() {
    alphaTest();
    vec4 albedo = uHasTexture ? texture(uAlbedo, vUV * uTiling) : vec4(1.0);
    vec3 color = toLinear(uColor) * albedo.rgb;
    float outputAlpha = 1.0;
    if (uAlphaBlend) {
        outputAlpha = uOpacity * albedo.a;
        if (uHasOpacityMap) {
            outputAlpha *= texture(uOpacityMap, vUV * uTiling).r;
        }
    }
    fragmentColor = vec4(color, outputAlpha);
}