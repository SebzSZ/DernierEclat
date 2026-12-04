#version 330 core

in vec2 vUV;
uniform sampler2D uAlbedo;
uniform bool uHasTexture;
uniform vec2 uTiling;
uniform bool uAlphaMask;
uniform float uAlphaCutoff;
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
    vec3 color=toLinear(uColor);
    if(uHasTexture) color*=texture(uAlbedo,vUV*uTiling).rgb;
    fragmentColor = vec4(color,1.0);
}