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

in vec3 vWorldPosition;

uniform vec3 uLightPosition;
uniform float uRange;

// Salida de color R32F, no gl_FragDepth: almacena distancia radial / alcance.
// El renderbuffer de profundidad resuelve qué superficie es visible en esta cara.
layout (location = 0) out float fragmentDepth;

void main() {
    alphaTest();
    fragmentDepth = clamp(length(vWorldPosition - uLightPosition) / uRange, 0.0, 1.0);
}